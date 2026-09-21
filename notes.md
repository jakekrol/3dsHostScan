# 2026-09-20

## Development plan

1. Host discovery
2. Port scan
3. Version detection

3ds-dev


## Development container

dkp-pacman requires an updated version of glibc. My Pop OS version uses an earler version.

Therefore, we use a devkitpro container instead.

## Finding templates

```
docker run --rm \
    devkitpro/devkitarm:20260610 \
    sh -c 'find /opt/devkitpro -path "*templates*" -maxdepth 6 -type f -name Makefile 2>/dev/null | head'
# notable output: /opt/devkitpro/examples/3ds/templates/application/Makefile
```

copy template into project
```
docker run --rm \
    -v "$PWD:/source" \
    devkitpro/devkitarm:20260610 \
    sh -c 'cp /opt/devkitpro/examples/3ds/templates/application/Makefile /source/Makefile'
```


build
```
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'
```

upload

```
ftp 10.0.0.100 5000
cd 3ds
mkdir nmap3ds
cd nmap3ds
put nmap3ds.3dsx
```

## next steps

- document the upload step better
- read try re-naming the app in homebrew launcher
- start developing host discovery feature

