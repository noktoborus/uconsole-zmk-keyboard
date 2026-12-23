FROM docker.io/zmkfirmware/zmk-build-arm:4.1-branch@sha256:56d1dbf8197a4d39650c09e95b558f57ce904ce7d9509ada9d025e12431b7066

RUN set -eu; \
    arch=$(uname -m); \
    case "$arch" in \
        aarch64) sha=2d465847eb1d05f876270494f51034de9ace9abe87a4222d079f3360240184d3 ;; \
        x86_64) sha=8f6903f8ceb084d9227b9ef991490413014d991874a1e34074443c2a72b14dbd ;; \
        *) echo "Unsupported architecture: $arch" >&2; exit 1 ;; \
    esac; \
    name=arm-gnu-toolchain-14.3.rel1-$arch-arm-none-eabi; \
    url=https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu/14.3.rel1/binrel; \
    python3 -c 'import sys, urllib.request; urllib.request.urlretrieve(sys.argv[1], "gcc.tar.xz")' "$url/$name.tar.xz"; \
    echo "$sha  gcc.tar.xz" | sha256sum -c -; \
    python3 -m tarfile --filter data -e gcc.tar.xz /opt; \
    mv "/opt/$name" /opt/arm-gnu; \
    rm gcc.tar.xz

ENV PATH="/opt/arm-gnu/bin:${PATH}" UCONSOLE_WEST_DIR=/west
WORKDIR /src
