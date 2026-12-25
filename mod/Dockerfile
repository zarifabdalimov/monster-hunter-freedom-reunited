# Build environment for the decompilation on any host (the compilers are x86 Linux/Windows programs).
# Mirrors .github/workflows/build.yml. No game files go into the image.
FROM --platform=linux/amd64 python:3.13-trixie
RUN dpkg --add-architecture i386 && apt-get update -qq && apt-get install -y -qq --no-install-recommends \
    libc6:i386 file build-essential patch bzip2 gpgv wget git ninja-build 7zip \
    libgmp-dev libmpfr-dev bison flex texinfo && rm -rf /var/lib/apt/lists/*
COPY requirements-decomp.txt /tmp/requirements.txt
RUN pip install -q --root-user-action=ignore -r /tmp/requirements.txt numpy
RUN git config --system --add safe.directory '*'
WORKDIR /work
