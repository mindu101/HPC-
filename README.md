# 要求
1. 基准：实现参考程序，作为结果校验和性能比较基线。
2. SIMD：向量化连续的内层列循环。可使用 SIMD 指令或编译器 SIMD 指令，并提交编译器向量
化报告或其他向量化证据。
3. pthread：将内部行或行块分配给多个线程，正确处理任务划分、线程创建和同步。
4. OpenMP：使用 OpenMP 并行化网格更新循环，并说明线程数与循环划分策略。
5. MPI：按行将网格划分给多个进程，通过 halo 行交换完成跨进程边界更新；支持行数不能被进
程数整除的情况。
6. HIP：在 DCU 上完成网格更新，说明线程块与网格的映射、每轮迭代的数据交换或同步方式。
所有实现必须遵守同⼀数学定义和边界条件。
7.可选加分：实现 MPI + HIP混合版本，或提出并验证
⼀种减少数据传输、改善访存合并或提⾼缓存利⽤率的⽅法。

## 目前进展
1. 基准已完成
2. pthread完成，四个线程，91%的并行效率，加速比3.65

## 在 Mac 上编辑，在 Ubuntu 上编译

以 HPC 文件夹打开 VS Code。当前 Mac 的工作区使用 clangd，按 Linux x86-64、Alder Lake 和 C++17 解析代码。头文件缓存和编译参数只在本机的 `.vscode` 中。写 AVX2 时先包含 `<immintrin.h>`。本地启用了 OpenMP 解析，实际编译选项按下表选择。

保存文件后按 **⌘⇧B** 在远端编译检查，按 **⌘⇧M** 查看问题。运行时从“任务 → 运行任务”选择“HPC: 远端编译并运行当前文件”，也可以在终端执行以下命令。F5 仍使用 Mac 本机调试配置。

```bash
./remote-run.sh --check SIMD.cpp
./remote-run.sh SIMD.cpp
OMP_NUM_THREADS=4 ./remote-run.sh openmp.cpp
HPC_NP=2 ./remote-run.sh mpi.cpp
HPC_MODE=simd ./remote-run.sh test.cpp
```

| 文件名特征（忽略大小写） | 模式 | 远端行为 |
| --- | --- | --- |
| 其他，如 baselink、phtread | cpu | g++，启用 pthread |
| simd、avx | simd | 加上 -fopenmp-simd 和向量化报告 |
| openmp、omp | openmp | 加上 -fopenmp，默认 4 线程 |
| mpi | mpi | mpicxx 编译，mpirun 默认 2 进程 |
| hip 或同时包含 mpi 和 hip | hip、mpi-hip | 需要 hipcc，混合模式还需 Open MPI，当前机器未安装 hipcc |

CPU 模式共用 `-std=c++17 -O3 -march=native -fno-tree-vectorize -Wall -Wextra -pthread`。GCC 自动向量化已关闭，手写 SIMD 内建函数仍然有效。每次仅上传一个源文件，程序无需交互输入，运行结束后清理临时文件。可用 `HPC_HOST` 和 `HPC_PORT` 覆盖脚本中的 SSH 地址和端口。

脚本从同目录的 `.hpc-password` 自动读取一行明文密码。该文件已加入 Git 忽略列表，请保持权限为 `600`。首次连接需核对服务器指纹。删除密码文件后恢复 SSH 默认登录方式。
