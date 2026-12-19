#include <cstdlib>
#include <iostream>
#include <sys/time.h>
#include <utility>
#include <pthread.h>
#include <immintrin.h>
#include <omp.h>
const int N=1024;//64,257,1024
const int M=1536;//96,389,1536
const int T=1000;//10,50,100
// const int N=257;//64,257,1024
// const int M=389;//96,389,1536
// const int T=50;//10,50,100
// const int N=64;//64,257,1024
// const int M=96;//96,389,1536
// const int T=10;//10,50,100
const int Num_thread=4;
const float ax=0.2;
const float ay=0.2;
int ids[Num_thread];
float *MatA=new float[N*M];
float *MatB=new float[N*M];
float *Mat_mid=new float[N*M];
float *Mat_res=new float[N*M];


int main()
{
    //初始化
    for(int i=0;i<=Num_thread-1;i++)
    {
        ids[i]=i+1;
    }
    for(int i=0;i<N;i++)
    {
        for(int j=0;j<M;j++)
        {
            float kkk=rand()%100;
            MatA[i*M+j]=(float)(kkk);
            MatB[i*M+j]=(float)(kkk);
            Mat_mid[i*M+j]=kkk;
        }
    }


    timeval start,end;
    gettimeofday(&start,NULL);
    for(int i=0;i<T;i++)
    {
        for(int x=1;x<N-1;x++)
        {
            for(int y=1;y<M-1;y++)
            {
                //renew
                MatB[x*M+y]=MatA[x*M+y]+ax*(MatA[x*M+y-1]-2*MatA[x*M+y]+MatA[x*M+y+1])+ay*(MatA[(x-1)*M+y]-2*MatA[x*M+y]+MatA[(x+1)*M+y]);
            }
        }
        std::swap(MatA,MatB);
    }
    gettimeofday(&end,NULL);

    //保存现场
        for(int i=0;i<N;i++)
        {
            for(int j=0;j<M;j++)
                {
                    Mat_res[i*M+j]=MatA[i*M+j];

                }
        }


    //回到初始状态
    for(int i=0;i<N;i++)
    {
        for(int j=0;j<M;j++)
        {
            MatA[i*M+j]=Mat_mid[i*M+j];
            MatB[i*M+j]=Mat_mid[i*M+j];
        }
    }


    //SIMD优化
    timeval pstart,pend;
    gettimeofday(&pstart,NULL);
    __m256 up;
    __m256 down;
    __m256 left;
    __m256 right;
    __m256 mid;
    for(int i=0;i<T;i++)
    {
        #pragma omp parallel for schedule(static)
        for(int x=1;x<N-1;x++)
        {
            int y=1;
            for(;y+8<M-1;y+=8)
                {
                    up=_mm256_loadu_ps(&MatA[(x-1)*M+y]);
                    left=_mm256_loadu_ps(&MatA[(x)*M+y-1]);
                    mid=_mm256_loadu_ps(&MatA[x*M+y]);
                    right=_mm256_loadu_ps(&MatA[(x)*M+y+1]);
                    down=_mm256_loadu_ps(&MatA[(x+1)*M+y]);
                    __m256 twice=_mm256_add_ps(mid, mid);
                    __m256 dx=_mm256_add_ps(_mm256_sub_ps(left,twice),right);
                    __m256 dy=_mm256_add_ps(_mm256_sub_ps(up,twice),down);
                    __m256 res=_mm256_fmadd_ps(_mm256_set1_ps(ax),dx,mid);
                    res=_mm256_fmadd_ps(_mm256_set1_ps(ay),dy,res);
                    _mm256_storeu_ps(&MatB[x*M+y],res);
                }
            for(;y<M-1;y++)
            {
                MatB[x*M+y]=MatA[x*M+y]+ax*(MatA[x*M+y-1]-2*MatA[x*M+y]+MatA[x*M+y+1])+ay*(MatA[(x-1)*M+y]-2*MatA[x*M+y]+MatA[(x+1)*M+y]);
            }
        }
        std::swap(MatA,MatB);
    }
       
    





    gettimeofday(&pend,NULL);

    //验证
    double ver=0;
    for(int i=0;i<N;i++)
    {
        for(int j=0;j<M;j++)
        {
            ver+=MatA[i*M+j]-Mat_res[i*M+j];
        }
    }



    double Time1,Time;
    Time = (end.tv_sec - start.tv_sec) * 1e6;
	Time = (Time + end.tv_usec - start.tv_usec) * 1e-6;
    std::cout<<"基准"<<std::endl;
    std::cout<<Time<<std::endl<<"优化后"<<std::endl;
    Time1 = (pend.tv_sec - pstart.tv_sec) * 1e6;
	Time1 = (Time1 + pend.tv_usec - pstart.tv_usec) * 1e-6;
    std::cout<<Time1<<std::endl;
    std::cout<<ver<<std::endl;
    std::cout<<Time/Time1<<std::endl;
// mindu@mindudeMacBook-Air HPC % ./remote-run.sh openmp.cpp
// HPC run [openmp] mindu@10.85.185.39
// 基准
// 0.905945
// 优化后
// 0.072345
// 0
// 12.5226
// mindu@mindudeMacBook-Air HPC % ./remote-run.sh openmp.cpp
// HPC run [openmp] mindu@10.85.185.39
// 基准
// 0.923932
// 优化后
// 0.077048
// 0
// 11.9916
// mindu@mindudeMacBook-Air HPC % ./remote-run.sh openmp.cpp
// HPC run [openmp] mindu@10.85.185.39
// 基准
// 0.911762
// 优化后
// 0.075411
// 0
// 12.0906
// mindu@mindudeMacBook-Air HPC % 
//12倍加速比，在T=1000时波动相对较小，原有的数据范围波动很大
//我设置了不自动向量化，实际贡献三倍多一点
}
