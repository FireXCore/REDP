#!/usr/bin/env bash
set -euo pipefail
# Usage: bash tests/security/run.sh .
src=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
cd "$src"
mkdir -p build
python3 - <<'PY'
from pathlib import Path
s=Path('redp.cpp').read_text()
a='EVP_CIPHER_CTX* ctx=EVP_CIPHER_CTX_new();'
b='void block(uint64_t path,uint64_t counter,uint8_t out[16]){'
assert s.count(a)==s.count(b)==1
s=s.replace(a,'uint64_t audit_blocks=0;\n '+a).replace(b,b+'++audit_blocks;').replace('#include "vendor/alf/alf.h"','#include "../vendor/alf/alf.h"')
Path('build/redp_instrumented.cpp').write_text(s)
PY
cp "$here/security_audit.cpp" build/security_audit.cpp
${CXX:-g++} -std=c++17 -O3 -march=native build/security_audit.cpp -lcrypto -o build/security_audit
build/security_audit
