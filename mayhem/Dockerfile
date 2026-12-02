# syntax=docker/dockerfile:1.7
# Commit image for DiligentCore (savantenvs). Small form on the org base.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# DiligentCore's ThirdParty/ libraries are git submodules, so the checkout the image is built from
# has empty directories there. Fetch each one at the exact commit upstream's tree pins
# (`git ls-tree HEAD ThirdParty/`) into /opt/toolchains/deps/<name>-<sha>/src. build.sh links
# ThirdParty/<name> to it, so the upstream CMake build runs unchanged and offline.
USER root
# Window-system headers the Vulkan loader shim (volk) includes on Linux; no GPU or display is used.
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends libx11-dev libxcb1-dev libwayland-dev \
 && rm -rf /var/lib/apt/lists/*
RUN set -eux; fetchto() { mkdir -p "$1"; cd "$1"; git init -q; \
      case "$2" in https://*) u="$2";; *) u="https://github.com/DiligentGraphics/$2";; esac; git remote add origin "$u"; \
      git fetch -q --depth 1 origin "$3"; git checkout -q FETCH_HEAD; \
      test "$(git rev-parse HEAD)" = "$3"; rm -rf .git; }; \
    fetch() { fetchto "/opt/toolchains/deps/$1-$3/src" "$2" "$3"; }; \
    fetch glslang        glslang         e1b562a8bed273a02f30b59b66a5d499793cede5; \
    fetch SPIRV-Cross    SPIRV-Cross     f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7; \
    fetch SPIRV-Tools    SPIRV-Tools     cdeeb00745af6384d650807cf804a23a35cc7550; \
    fetch SPIRV-Headers  SPIRV-Headers   496543121ce6419f23d6fa5d7194ba66c36212d2; \
    fetch googletest     googletest      988ea2c1798de7779f656df2281dd36d6039a17a; \
    fetch Vulkan-Headers Vulkan-Headers  6802bb4733b63ed5efd3adb308a6c885ef180ea1; \
    fetch volk           volk            54fc0d7a72887cbfc5b030d26897b2b40ac53fb8; \
    fetch xxHash         xxHash          680bf463fa1ca0461b9a7c2dab7556e1f54cf4cf; \
    # ThirdParty/abseil-cpp/CMakeLists.txt FetchContent-clones abseil at this revision at configure time.
    fetch abseil-cpp     https://chromium.googlesource.com/chromium/src/third_party/abseil-cpp af5aede14a0b4013be6890148d34e0fd7b1fac69; \
    # ThirdParty/dawn/CMakeLists.txt FetchContent-clones DiligentGraphics/dawn (tag
    # msvc-x86-queue-serial-fix2 = 215ed78c) plus three of its submodules at configure time. Needed
    # for WebGPU, which the fuzz build turns on for the WGSL targets (Tint WGSL reader/inspector).
    DAWN=/opt/toolchains/deps/dawn-215ed78cf911594b1ecbf8d4dd2bf3ecc3ba55af/src; \
    fetch dawn dawn 215ed78cf911594b1ecbf8d4dd2bf3ecc3ba55af; \
    fetchto "$DAWN/third_party/jinja2"     https://chromium.googlesource.com/chromium/src/third_party/jinja2 fde3c16799bd5937e4f15aedc9037c89f96236b9; \
    fetchto "$DAWN/third_party/markupsafe" https://chromium.googlesource.com/chromium/src/third_party/markupsafe 4256084ae14175d38a3ff7d739dca83ae49ccec6; \
    fetchto "$DAWN/third_party/webgpu-headers/src" https://chromium.googlesource.com/external/github.com/webgpu-native/webgpu-headers a1dc77409bb2b8bd80540cbf4b8db219e123e909; \
    chmod -R a+rX,go-w /opt/toolchains/deps

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
