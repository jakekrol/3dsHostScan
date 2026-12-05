# 2026-12-4

## goals

1. view results file
2. do full subnet run
3. debug final page table view

## goal 1: view results file

- start ftpd on 3ds
- curl file to computer

## goal 2: do full subnet run


# 2026-12-3

## goals

1. add write & read table functions
2. debug final page table view

# 2026-12-2

## summary

- made sdmc:/3dscan dir
- added pagination support for table viewing

## next steps

- add write and read table functions
- debug final page table viewing

# 2026-11-28

## summary

- 1 page of results table can be viewed

## next steps

- allow saving tabular result
- pre-compute a full run for test viewing
- add pagination support

# 2026-11-25

## summary

- shortened timeout to 0.5 sec. use 2 attempts per host:port scan. 1 second total.
- cleaned up UI

## next steps

- display results table
- test wider port range
- finalize code and publicize

# 2026-11-22

## goals

1. scan entire private network work at relevant ports
2. make simple interface to display results

## summary

- added loop over hosts and ports
- added interrupt support

## next steps

- Try shortening timeout and test for TP/FP to speed up
- If timeout can be sig. shortened. Then setup results output summary
- If timeout needs to be 3 sec, then switch to an interactive query and result interface.

# 2026-10-18

## goals

1. scan entire private network work at relevant ports
2. plan interface for application

# 2026-10-16

## goals

1. scan entire private network work at relevant ports
2. plan interface for application

## goal 1: scan entire private network at relevant ports



## next steps

- debug host start printing.

# 2026-10-05

## goals

1. debug tcp connection failure

3ds client
```
// probe 1
// immediate
# connect() returend -1, errno=119
// after a few seconds
# connection failed
// probe 2
# connection returned -1, errno=119
# connection timeout
# result_pass=-1 result_fail=-1
```

note: errno=119=EINPROGRESS

ECONNREFUSED | 111
ETIMEDOUT | 116
EINPROGRESS | 119

```
//probe1
# connect() returend -1, errno=119
# EINPROGRESS=119
# ECONNREFUSED=111
# ETIMEDOUT=116
# SO_ERROR=-26
# ECONNREFUSED=111 ETIMEDOUT=116
# connection failed
// probe 2
# connect() returend -1, errno=119
# EINPROGRESS=119
# ECONNREFUSED=111
# ETIMEDOUT=116
# connection timeout
# result_pass=-1 result_fail=-1

```

working now, the trick is to call connect() again after socket is ready.

## summary

- removed getsockopt() code to handle result bc this is known to be unreliable on 3ds
- after initial socket setup, a second connect() call is made and evaluated for result

## next steps

- simplify code and document
- feature: scan entire private ipv4 at relevant ports
  - use netmask and ip to get subnet range
- plan final interface
- finalize

# 2026-10-02

## goals

1. document build and 3dslink
2. understand why tcp probe is being received by server, but client (3ds) does not record this

## goal 2: document build and 3dslink

client
```
# connect() returned -1, errno=119
# connection timeout
# connect() returned -1, errno=119
# connection timeout
# result_pass=-1 result_fail=-1
```

server
```
Exception occurred during processing of request from ('10.0.0.100', 60489)
Traceback (most recent call last):
  File "/home/jake/miniconda3/lib/python3.13/socketserver.py", line 697, in process_request_thread
    self.finish_request(request, client_address)
    ~~~~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^
  File "/home/jake/miniconda3/lib/python3.13/http/server.py", line 1317, in finish_request
    self.RequestHandlerClass(request, client_address, self,
    ~~~~~~~~~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
                             directory=args.directory)
                             ^^^^^^^^^^^^^^^^^^^^^^^^^
  File "/home/jake/miniconda3/lib/python3.13/http/server.py", line 672, in __init__
    super().__init__(*args, **kwargs)
    ~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^
  File "/home/jake/miniconda3/lib/python3.13/socketserver.py", line 766, in __init__
    self.handle()
    ~~~~~~~~~~~^^
  File "/home/jake/miniconda3/lib/python3.13/http/server.py", line 436, in handle
    self.handle_one_request()
    ~~~~~~~~~~~~~~~~~~~~~~~^^
  File "/home/jake/miniconda3/lib/python3.13/http/server.py", line 404, in handle_one_request
    self.raw_requestline = self.rfile.readline(65537)
                           ~~~~~~~~~~~~~~~~~~~^^^^^^^
  File "/home/jake/miniconda3/lib/python3.13/socket.py", line 719, in readinto
    return self._sock.recv_into(b)
           ~~~~~~~~~~~~~~~~~~~~^^^
ConnectionResetError: [Errno 104] Connection reset by peer
----------------------------------------
```

i noticed the waittime was only set to 1 second.

increased to 10 seconds now

client connection fails instead of timing out
```
...
# connection failed
...
```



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

