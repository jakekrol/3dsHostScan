#!/usr/bin/env bash
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; 3dslink -a 10.0.0.100 host_discovery.3dsx'