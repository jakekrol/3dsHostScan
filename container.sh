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
