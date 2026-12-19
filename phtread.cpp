#include <cstdlib>
#include <iostream>
#include <sys/time.h>
#include <utility>
#include <pthread.h>
const int N=1024;//64,257,1024
const int M=1536;//96,389,1536
const int T=100;//10,50,100
// const int N=257;//64,257,1024
// const int M=389;//96,389,1536
// const int T=50;//10,50,100
// const int N=64;//64,257,1024
// const int M=96;//96,389,1536
// const int T=10;//10,50,100
const int Num_thread=10;
const float ax=0.2;
const float ay=0.2;
int ids[Num_thread];
float *MatA=new float[N*M];
float *MatB=new float[N*M];
float *Mat_mid=new float[N*M];
float *Mat_res=new float[N*M];
void *solve(void * arg)
{
    int id=*(int *)arg;
    int step=((N-2)/Num_thread);
    int remain=(N-2)%Num_thread;
    int mystep=step;
    if(id<=remain)mystep++;
    int start=(id-1)*step+std::min(id-1,remain)+1;
    int end=start+mystep;
    for(int x=start;x<end;x++)
    {
        for(int y=1;y<M-1;y++)
        {
            MatB[x*M+y]=MatA[x*M+y]+ax*(MatA[x*M+y-1]-2*MatA[x*M+y]+MatA[x*M+y+1])+ay*(MatA[(x-1)*M+y]-2*MatA[x*M+y]+MatA[(x+1)*M+y]);
        }
    }
    return NULL;
}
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


    //thread优化
    timeval pstart,pend;
    pthread_t thread[Num_thread];
    gettimeofday(&pstart,NULL);
    for(int i=0;i<T;i++)
    {
        for(int kk=0;kk<Num_thread;kk++)
        {
            ids[kk]=kk+1;
            pthread_create(&thread[kk],NULL,solve,&ids[kk]);
        }
        for(int kk=0;kk<Num_thread;kk++)
        {
            pthread_join(thread[kk],NULL);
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



    double Time,Time1;
    Time = (end.tv_sec - start.tv_sec) * 1e6;
	Time = (Time + end.tv_usec - start.tv_usec) * 1e-6;
    std::cout<<"基准"<<std::endl;
    std::cout<<Time<<std::endl;
    Time1 = (pend.tv_sec - pstart.tv_sec) * 1e6;
	Time1 = (Time1 + pend.tv_usec - pstart.tv_usec) * 1e-6;
    std::cout<<Time1<<std::endl;
    std::cout<<ver<<std::endl;
    std::cout<<Time/Time1;
    //第三组mac
    // 0.839225
    // 0.23039
    // 加速比3.65，四个线程的测试，并行效率91%
// 基准linux
// 0.094992
// 0.025355
// 0
// 3.74648%   


}
