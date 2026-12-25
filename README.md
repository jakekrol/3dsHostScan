# 3DS Host Scan

![](./img/icon.png)

3DS homebrew app to scan for reachable hosts.

![](./img/1900-10-25_13-12-11.307_bot.bmp)

## Warning

Scanning networks can be illegal. Use on authorized networks only.

## Install

For **users**.

Upload .3dsx file to `sdmc:/3ds/`. [ftpd](https://github.com/mtheall/ftpd) recommended.

Once uploaded, HostScan is launchable from homebrew.

## Build

For **developers**.

1. Setup

```
# devkitpro has 3DS library code necessary to compile
# here, docker is used. other devkitpro install options exist
docker pull devkitpro/devkitarm:20260610
```

2. Build

```
# compile inside container
docker run --rm \
        -v "$PWD:/source" \
        -w /source \
        devkitpro/devkitarm:20260610 \
        sh -c 'export PATH="$DEVKITARM/bin:$PATH"; make'
```

3. Upload to 3DS

Launch homebrew. Press Y to start 3DSlink netloader.

An IP will show. Use in command below.

```
docker run --rm \
    -v "$PWD:/source" \
    -w /source \
    devkitpro/devkitarm:20260610 \
    sh -c 'export PATH="$DEVKITARM/bin:$PATH"; 3dslink -a <device_ip> HostScan.3dsx'
```

Once successful, app launches.

After exiting, app remains visible on homebrew launcher.

## Usage

1. Launch 3DSHostScan and press `A` to begin scan.

2. Results can be viewed in two ways.

    i) View results in app by pressing `X` once the scan is complete. Use `UP` and `DOWN` to scroll pages.

    ii) Or, use [ftpd](https://github.com/mtheall/ftpd) to download `sdmc:/HostScan/results.tsv` to your computer.

## Example

For example, 3DSHostScan detected services on a gateway (10.0.0.1; DNS [53], HTTP [80], & HTTPS [443]) and on a laptop (10.0.0.40; SSH [22], HTTP [8000], minecraft [25565]).

```
head -n 1 results.tsv; awk '$1=="10.0.0.1" || $1=="10.0.0.40"' results.tsv 
host    22      23      53      80      443     445     631     8000    25565
10.0.0.1        0       0       1       1       1       0       0       0       0
10.0.0.40       1       0       0       0       0       0       0       1       1
```

## Extensions

- Parallelize probes
- Flexible hosts and ports
- Single probe mode
- Write debug log
