#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <assert.h>
#include <stdarg.h>

#define SHIVA_CRS_FETCH_POV "libCRS fetch pov /opt/shiva-crs/pov"
#define SHIVA_CRS_GET_BUILD_ARTIFACTS "libCRS download-build-output " \
				      "build /opt/shiva-crs/build-artifacts"

#define SHIVA_CRS_PATCH_SEARCH_PATH "/opt/shiva-crs/patches"

#define SHIVA_CRS_POV_PATH "/opt/shiva-crs/pov"
#define SHIVA_CRS_POV_RESPONSE_PATH "/opt/shiva-crs/pov.log"

#define SHIVA_CRS_ENABLE_LOGGING "libCRS register-log-dir /opt/shiva-crs/log"

#define MAX_PDATA_LEN 8192 * 10

/*
 * Run command and optionally store the commands output (stderr,stdout)
 * in output in heap allocated buffer: char **out
 */
bool shiva_crs_run_command(char **out, size_t *out_len, char *fmt, ...)
{
	FILE *pd;
	char buf[PATH_MAX], cmd[PATH_MAX];
	char *data;
	va_list va;
	size_t used = 0;
	size_t slen;

	if (out != NULL) 
		*out = NULL;
	if (out_len) 
		*out_len = 0;

	va_start(va, fmt);
	vsnprintf(cmd, PATH_MAX, fmt, va);
	va_end(va);

	pd = popen(cmd, "r");
        if (pd == NULL) {
                perror("popen");
                return false;
        }

	data = malloc(MAX_PDATA_LEN);
	if (data == NULL) {
		perror("malloc");
		return false;
	}
	size_t max_len = MAX_PDATA_LEN;

        while (fgets(buf, sizeof(buf), pd) != NULL) {
		slen = strlen(buf);
		if (used + slen + 1 > max_len) {
			max_len <<= 1;
			char *tmp  = realloc(data, max_len);
			if (tmp == NULL) {
				free(data);
				pclose(pd);
				return false;
			}
			data = tmp;
		}
		memcpy(&data[used], buf, slen);
		used += slen;
		data[used] = '\0';
                fprintf(stdout, "%s", buf);
	}
        fflush(stdout);
	pclose(pd);

	printf("used: %d\n", used);
	if (out_len)
		*out_len = used;
	if (out)
		*out = data;

	return true;
}
char * shiva_crs_get_binary_path(void)
{
	char *tmp = getenv("OSS_CRS_TARGET_HARNESS");
	char path[PATH_MAX];

	/*
	 * This program should only ever run in the context of an
	 * OSS-CRS campaign, so this should never be NULL.
	 */
	assert(tmp != NULL);

	/*
	 * Our previous call to libCRS places the build
	 * output into /opt/shiva-crs/build-artifacts
	 */
	snprintf(path, sizeof(path), "/opt/shiva-crs/build-artifacts/%s", tmp);
	return strdup(path);
}

int main(int argc, char **argv)
{
	int i;
	bool res;
	const char *bin_path, *bin_name;
	FILE *fp;
	char *output; // piped command output is stored here, from libcrs executed tools
	size_t output_len; // length in bytes of piped command output. Used to analyze Sanitizer report.

	fprintf(stdout, "Running shiva-crs ./run prog\n");

	res = shiva_crs_run_command(NULL, NULL, SHIVA_CRS_ENABLE_LOGGING);
	if (res == false) {
		fprintf(stderr, "failed to enable libCRS logging\n");
		exit(EXIT_FAILURE);
	}

	fp = fopen("/opt/shiva-crs/log/shiva-crs-run.txt", "a+");
	if (fp == NULL) {
		perror("fopen");
		exit(EXIT_FAILURE);
	}
	/*
	 * Fetch the POV's for the harness
	 */
	res = shiva_crs_run_command(NULL, NULL, SHIVA_CRS_FETCH_POV);
	if (res == false) {
		fprintf(fp, "Failed to get POV, failed to run command: %s\n",
		    SHIVA_CRS_FETCH_POV);
		exit(EXIT_FAILURE);
	}
	fprintf(fp, "Successfully fetched POV artifacts\n");
	fflush(fp);

	/*
	 * Fetch the build artifacts so we can get the binary path
	 */
	res = shiva_crs_run_command(NULL, NULL, SHIVA_CRS_GET_BUILD_ARTIFACTS);
	if (res == false) {
		fprintf(fp, "Failed to get build-artifacts, failed to run command: %s\n",
		    SHIVA_CRS_GET_BUILD_ARTIFACTS);
		exit(EXIT_FAILURE);
	}

	fprintf(fp, "Successfully fetched BUILD artifacts\n");
	fflush(fp);

	bin_path = shiva_crs_get_binary_path();
	if (bin_path == NULL) {
		fprintf(fp, "shiva_crs_get_binary_path() failed. Did we get the build artifacts?\n");
		exit(EXIT_FAILURE);
	}

	/*
	 * Prelink the binary with the Shiva prelinker. This does 2 things:
	 * 1. Installs the patch meta-data into the binary (i.e. patch search path and basename)
	 * 2. Sets /lib/shiva as the ELF interpreter for the binary.
	 * 3. Performs control flow analysis and stores the results in .shiva.xref and .shiva.branch
	 */
	char *patch_basename = "patch.o";

	res = shiva_crs_run_command(NULL, NULL, "shiva-ld -i /lib/shiva -s %s -p %s -e %s -o %s",
	    SHIVA_CRS_PATCH_SEARCH_PATH, patch_basename, bin_path, bin_path);
	if (res == false) {
		fprintf(fp, "Failed to prelink %s with shiva-ld\n", bin_path);
		exit(EXIT_FAILURE);
	}
	
	bin_name = strrchr(bin_path, '/');
	assert(bin_name != NULL);
	bin_name += 1;

	char *pov_path = alloca(strlen(SHIVA_CRS_POV_PATH) + 255);
	strcpy(pov_path, SHIVA_CRS_POV_PATH);
	strcat(pov_path, "/crashme.img");

	/*
	 * Test the POV with the patch
	 */
	system("mkdir -p /opt/shiva-crs/pov-response");

	res = shiva_crs_run_command(&output, &output_len,
	    "libCRS run-pov /opt/shiva-crs/pov/poc.bin /opt/shiva-crs/pov-response --harness %s",
	    bin_name);
	if (res == false) {
		fprintf(fp, "Failed to run POV with patch, exiting\n");
		exit(EXIT_FAILURE);
	}

	printf("Output of patched harness is %d bytes\n", output_len);
	for (i = 0; i < output_len; i++) {
		printf("%c", output[i]);
	}
	printf("\n");
	fflush(stdout);

	fclose(fp);
	exit(EXIT_SUCCESS);

}
