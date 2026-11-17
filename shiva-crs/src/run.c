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
				      "asan/build /opt/shiva-crs/build-artifacts"

#define SHIVA_CRS_PATCH_SEARCH_PATH "/opt/shiva-crs/patches"

#define SHIVA_CRS_POV_PATH "/opt/shiva-crs/pov"
#define SHIVA_CRS_POV_RESPONSE_PATH "/opt/shiva-crs/pov.log"

bool shiva_crs_run_command(char *fmt, ...)
{
	FILE *pd;
	char buf[PATH_MAX], cmd[PATH_MAX];
	va_list va;

	va_start(va, fmt);
	vsnprintf(cmd, PATH_MAX, fmt, va);

	if (strncmp(cmd, "libCRS", 6) != 0) {
		fprintf(stderr, "invalid command. must begin with \"libCRS\"\n");
		return false;
	}

	pd = popen(cmd, "r");
        if (pd == NULL) {
                perror("popen");
                exit(EXIT_FAILURE);
        }

        while (fgets(buf, sizeof(buf), pd) != NULL) {
                fprintf(stdout, "%s", buf);
        }
        fflush(stdout);
	fclose(pd);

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
	bool res;
	const char *bin_path, *bin_name;
	FILE *fp;

	fp = fopen("/opt/shiva-crs/log/shiva-crs-run.txt", "a+");
	if (fp == NULL) {
		perror("fopen");
		exit(EXIT_FAILURE);
	}
	/*
	 * Fetch the POV's for the harness
	 */
	res = shiva_crs_run_command(SHIVA_CRS_FETCH_POV);
	if (res == false) {
		fprintf(fp, "Failed to get POV, failed to run command: %s\n",
		    SHIVA_CRS_FETCH_POV);
		exit(EXIT_FAILURE);
	}
	fprintf(fp, "Successfully fetched POV artifacts\n");
	/*
	 * Fetch the build artifacts so we can get the binary path
	 */
	res = shiva_crs_run_command(SHIVA_CRS_GET_BUILD_ARTIFACTS);
	if (res == false) {
		fprintf(fp, "Failed to get build-artifacts, failed to run command: %s\n",
		    SHIVA_CRS_GET_BUILD_ARTIFACTS);
		exit(EXIT_FAILURE);
	}

	fprintf(fp, "Successfully fetched BUILD artifacts\n");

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

	res = shiva_crs_run_command("shiva-ld -i /lib/shiva -s %s -p %s -e %s -o %s",
	    SHIVA_CRS_PATCH_SEARCH_PATH, patch_basename, bin_path, bin_path);
	if (res == false) {
		fprintf(fp, "Failed to prelink %s with shiva-ld\n", bin_path);
		exit(EXIT_FAILURE);
	}
	
	bin_name = strrchr(bin_path, '/');
	assert(bin_name != NULL);
	bin_name += 1;

	/*
	 * Run the POV with the patch
	 */
	res = shiva_crs_run_command("libCRS run-pov %s %s --harness %s",
	    SHIVA_CRS_POV_PATH, SHIVA_CRS_POV_RESPONSE_PATH, bin_name);
	if (res == false) {
		fprintf(fp, "Failed to run POV with patch, exiting\n");
		exit(EXIT_FAILURE);
	}

}
