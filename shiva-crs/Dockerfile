FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    python3 \
    ca-certificates \
    curl \
    && rm -rf /var/lib/apt/lists/*

#COPY --from=libcrs . /opt/libCRS
#RUN /opt/libCRS/install.sh

# Copy Shiva tools (adjust path once submodule is added)
COPY ../shiva/tools/shiva-ld/shiva-ld /usr/local/bin/
COPY ../shiva/build/shiva /lib/shiva
COPY ../src/run.c /opt/shiva-crs/src/run.c
RUN gcc -O2 /opt/shiva-crs/src/run.c -o /opt/shiva-crs/run
COPY ../patches /opt/shiva-crs/patches
RUN mkdir -p /opt/shiva-crs/log

WORKDIR /opt/shiva-crs
CMD ["/opt/shiva-crs/run"]
