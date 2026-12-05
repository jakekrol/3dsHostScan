#!/usr/bin/env bash

host='10.0.0.100'
port='5000'
filepath='/3dscan/results.tsv'
curl "ftp://${host}:${port}${filepath}" > results.tsv
