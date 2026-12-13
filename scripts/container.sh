#!/usr/bin/env bash


# download image
digest="15b79ce75822c289538d8153da5fa7aafe5e6adc32ad8a575a197beca0f0761b"
docker pull \
    devkitpro/devkitarm@sha256:${digest}
# tag it for easier reference
docker tag \
    devkitpro/devkitarm@sha256:15b79ce75822c289538d8153da5fa7aafe5e6adc32ad8a575a197beca0f0761b \
    devkitpro/devkitarm:20260610

# test
docker run --rm \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; arm-none-eabi-gcc --version'

# build
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'

# send 3dsx with 3dslink
# go to homebrew and press "Y" to open 3dslink netloader
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; 3dslink -a 10.0.0.100 host_discovery.3dsx'

