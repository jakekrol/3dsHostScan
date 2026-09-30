# 2026-09-25

## goals

1. test tcp probe

done. had to use ai to handle connection waiting and checking result

## next steps

- find all addresses in the private network
- loop over all addresses and relevant port combos
- store results neatly
- present results

# 2026-09-24

## goals

1. plan the first host discovery implementation
2. write single tcp connection function

## goal 1: plan the first host discovery implementation

goal: check if host is up

approach: 

- try tcp connection to common service ports

interface for searching device:

- start app > perform host discovery > display results

## goal 2: write single tcp connection function

done. needs testing. main.tcp_probe

# 2026-09-23

## goals

1. Write server sockets and test connecting with client

see scratch/server and scratch/client


check if the port is listening on server
```
# shell 1
./server
# shell 2
ss -ltn | grep 8080
# LISTEN 0      3            0.0.0.0:8080       0.0.0.0:* 
```
note: 0.0.0.0 means in address any. it is not the actual address clients should connect to.

connect to server with ncat
```
# shell 2
# type "test<enter>" after running nc cmd
nc 127.0.0.1 8080
```

start server with C and connect with C
```
# shell 1
./server
# shell 2
./client
```

## next steps

- implement TCP scan for ports like SSH, web, etc.
- make minimal interface
- test on linux
- test on 3ds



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

``` bash
docker run --rm \
    devkitpro/devkitarm:20260610 \
    sh -c 'find /opt/devkitpro -path "*templates*" -maxdepth 6 -type f -name Makefile 2>/dev/null | head'
# notable output: /opt/devkitpro/examples/3ds/templates/application/Makefile
```

copy template into project
``` bash
docker run --rm \
    -v "$PWD:/source" \
    devkitpro/devkitarm:20260610 \
    sh -c 'cp /opt/devkitpro/examples/3ds/templates/application/Makefile /source/Makefile'
```


build
``` bash
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'
```

upload

``` bash
ftp 10.0.0.100 5000
cd 3ds
mkdir nmap3ds
cd nmap3ds
put nmap3ds.3dsx

```

build

``` bash
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'
```

send 3dsx with 3dslink

``` bash
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; 3dslink -a 10.0.0.100 source.3dsx'
```

## next steps

- read try re-naming the app in homebrew launcher
- start developing host discovery feature

