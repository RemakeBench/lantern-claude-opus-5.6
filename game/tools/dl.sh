#!/bin/zsh
# dl.sh <job> <HHMMSS stamp> <hash> <out relative to higgsfield/>   short form for results of this account
ext=${4##*.}; node tools/hf.mjs done $1 "https://d8j0ntlcm91z4.cloudfront.net/user_3KXjBm9gtvLcIPRocUTWYaEAbzo/hf_20261222_$2_$1.$3.$ext" $4
