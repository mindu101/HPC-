#include <hip/hip_runtime.h>
#include <iostream>
#include <sys/time.h>
const int N=1024;//64,257,1024
const int M=1536;//96,389,1536
const int T=100;//10,50,100
// const int N=257;//64,257,1024
// const int M=389;//96,389,1536
// const int T=50;//10,50,100
// const int N=64;//64,257,1024
// const int M=96;//96,389,1536
// const int T=10;//10,50,100
const float ax=0.2;
const float ay=0.2;
float *MatA=new float[N*M];
float *MatB=new float[N*M];
float *Mat_mid=new float[N*M];
float *Mat_res=new float[N*M];
const int block =256;
__global__ void deal()
{
    int col=blockIdx.x*blockDim.x+threadIdx.x;
    int row=blockIdx.y*blockDim.y+threadIdx.y;





}
int main()
{
    
    for(int i=0;i<N;i++)
        {
            for(int j=0;j<M;j++)
            {
            float kkk=rand()%100;
            MatA[i*M+j]=(kkk);
            MatB[i*M+j]=(kkk);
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




    //正式实现：
    timeval begin,ed;
    gettimeofday(&begin,NULL);
    float *MatA_HIP,*MatB_HIP;
    hipMalloc(&MatA_HIP,N*M*(sizeof(float)));
    hipMalloc(&MatB_HIP,N*M*(sizeof(float)));

    hipMemcpy(MatA_HIP, MatA, N*M,hipMemcpyHostToDevice);
    hipMemcpy(MatB_HIP, MatA, N*M, hipMemcpyHostToDevice);

    dim3 block_(16,16);
    dim3 grid_((M+16-1)/16,(N+16-1)/16);
    //向上取整
    for(int i=0;i<T;i++)
    {
        hipLaunchKernelGGL(kernelName, ...)
    }



}