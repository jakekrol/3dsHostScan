# 3dslink

3dslink is a convenient way to test the homebrew app

from the 3ds, open homebrew app and press `Y`

now, 3ds is accepting a .3dsx file for upload and launch

from the development machine (sender of .3dsx file)
```
application="host_discovery.3dsx"
ip="10.0.0.100"
# apparently, -a is not always necessary as usually the ip can be resolved automatically
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; 3dslink -a $ip $application
```

# build 

i build with devkitpro docker container

```
# from project dir
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'
```

# godmode9

## launch

hold <start> on boot

## features

- file manager


