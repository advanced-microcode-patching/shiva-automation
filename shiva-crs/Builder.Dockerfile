ARG target_base_image
FROM ${target_base_image}

RUN rm -f /usr/lib/python3.12/EXTERNALLY-MANAGED || true
ENV PIP_BREAK_SYSTEM_PACKAGES=1
COPY --from=libcrs . /opt/libCRS
RUN /opt/libCRS/install.sh

# Minimal submit script so the declared outputs are satisfied
COPY ../src/submit.sh /opt/shiva-crs/submit.sh
RUN chmod +x /opt/shiva-crs/submit.sh

CMD ["/opt/shiva-crs/submit.sh"]
