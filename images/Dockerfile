ARG BASE
FROM ${BASE}
ARG MESA
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    mesa-vulkan-drivers=${MESA} libgl1-mesa-dri=${MESA} libegl-mesa0=${MESA} libglx-mesa0=${MESA} \
    libgl1 libegl1 libvulkan1 && rm -rf /var/lib/apt/lists/*
