# env.sh: where the 6.18 build workspace lives, sourced by the build scripts.
# Override NB / K618 from environment to relocate outside the default build root:
#   NB    the build area (default ~/tapas-k618-build of the user the script runs as)
#   K618  the 6.18 tree: ws/, out-gki/, soc/, src/, tpmods/
K618_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
NB=${NB:-$(getent passwd "$(id -un)" | cut -d: -f6)/tapas-k618-build}
K618=${K618:-$NB/k618}
W=$K618/ws
O=$K618/out-gki
S=$K618/soc
R=$W/prebuilts/rust-toolchain/linux-x86/1.91.1.p3
CLANG=$W/prebuilts/clang/host/linux-x86/clang-r584948c/bin
TOOLS=$W/prebuilts/kernel-build-tools/linux_musl-x86/bin
if [ -d "$HOME/.local/libelf" ]; then
	export CPATH="$HOME/.local/libelf/include${CPATH:+:$CPATH}"
	export LIBRARY_PATH="$HOME/.local/libelf/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
fi
