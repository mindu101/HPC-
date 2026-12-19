#!/usr/bin/env bash
set -eu

script_dir=$(cd "$(dirname "$0")" && pwd)
password_file="$script_dir/.hpc-password"

# SSH 回调。主机指纹确认仍交给用户，只有登录密码提示才读取密码。
if [[ ${HPC_ASKPASS:-} == 1 ]]; then
    case "${1:-}" in
        *"assword:"*) exec cat "$password_file" ;;
        *)
            printf '%s ' "${1:-}" >/dev/tty
            IFS= read -r answer </dev/tty
            printf '%s\n' "$answer"
            ;;
    esac
    exit 0
fi

# 改成 Ubuntu 机器的 SSH 用户名和 IP，也可以通过环境变量覆盖。
host=${HPC_HOST:-mindu@10.85.185.39}
port=${HPC_PORT:-22}

action=run
if [[ ${1:-} == --check ]]; then action=check; shift; fi
if [[ $# != 1 || ! -f $1 || ! -r $1 ]]; then
    echo "用法: $0 [--check] <单个 C++ 或 HIP 文件>" >&2
    exit 2
fi
source_file="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
name=$(basename "$1" | tr '[:upper:]' '[:lower:]')
case "$name" in
    *.cpp|*.cc|*.cxx|*.hip) ;;
    *) echo "仅支持 .cpp、.cc、.cxx 或 .hip 源文件" >&2; exit 2 ;;
esac
mode=${HPC_MODE:-auto}
if [[ $mode == auto ]]; then
    case "$name" in
        *mpi*hip*|*hip*mpi*) mode=mpi-hip ;;
        *hip*) mode=hip ;;
        *mpi*) mode=mpi ;;
        *openmp*|*omp*) mode=openmp ;;
        *simd*|*avx*) mode=simd ;;
        *) mode=cpu ;;
    esac
fi
case "$mode" in
    cpu|simd|openmp|mpi|hip|mpi-hip) ;;
    *) echo "未知 HPC_MODE: $mode" >&2; exit 2 ;;
esac
np=${HPC_NP:-2}
threads=${OMP_NUM_THREADS:-4}
if ! [[ $np =~ ^[1-9][0-9]*$ && $threads =~ ^[1-9][0-9]*$ ]]; then
    echo "进程数和线程数须为正整数" >&2
    exit 2
fi

ssh_options=(-T -x -o ConnectTimeout=10)
if [[ -s $password_file ]]; then
    export HPC_ASKPASS=1 SSH_ASKPASS="$script_dir/remote-run.sh" SSH_ASKPASS_REQUIRE=force
    ssh_options+=(-o PreferredAuthentications=publickey,password -o NumberOfPasswordPrompts=1)
fi

# 只把已验证的模式和数字传入远端 shell。
echo "HPC $action [$mode] $host" >&2
ssh "${ssh_options[@]}" -p "$port" -- "$host" \
    "mode=$mode action=$action np=$np threads=$threads" '
    set -eu
    work=$(mktemp -d "$HOME/hpc.XXXXXXXX")
    cleanup() {
        for file in "$work/main.cpp" "$work/program"; do
            if [ -f "$file" ]; then unlink "$file"; fi
        done
        rmdir "$work"
    }
    trap cleanup EXIT
    cd "$work"
    cat > main.cpp
    set -- -std=c++17 -O3 -Wall -Wextra -pthread -fdiagnostics-color=never
    compiler=g++
    case "$mode" in
        hip|mpi-hip)
            command -v hipcc >/dev/null || { echo "远端未找到 hipcc，请使用已配置 HIP 的节点。" >&2; exit 1; }
            compiler=hipcc
            if [ "$mode" = mpi-hip ]; then
                export OMPI_CXX=hipcc
                compiler=mpicxx
            fi ;;
        *)
            set -- "$@" -march=native -fno-tree-vectorize
            case "$mode" in
                simd) set -- "$@" -fopenmp-simd -fopt-info-vec-optimized ;;
                openmp) export OMP_NUM_THREADS="$threads"; set -- "$@" -fopenmp ;;
                mpi) compiler=mpicxx ;;
            esac ;;
    esac
    "$compiler" "$@" main.cpp -o program
    if [ "$action" = run ]; then
        case "$mode" in
            mpi|mpi-hip) mpirun -np "$np" ./program ;;
            *) ./program ;;
        esac
    fi
' < "$source_file" 2> >(HPC_FILE="$source_file" awk '
    /^main[.]cpp:/ { $0 = ENVIRON["HPC_FILE"] substr($0,9) }
    { print; fflush() }
' >&2)
