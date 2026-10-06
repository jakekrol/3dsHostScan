#!/usr/bin/env bash

docker run --rm \
	-v "$PWD:/source" \
	-w /source \
	devkitpro/devkitarm:20260610 \
	sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'