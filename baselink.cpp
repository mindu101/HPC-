#include <cstdlib>
#include <iostream>
#include <sys/time.h>
#include <utility>
// const int N=1024;//64,257,1024
// const int M=1536;//96,389,1536
// const int T=100;//10,50,100
// const int N=257;//64,257,1024
// const int M=389;//96,389,1536
// const int T=50;//10,50,100
const int N=64;//64,257,1024
const int M=96;//96,389,1536
const int T=10;//10,50,100
const float ax=0.2;
const float ay=0.2;
int main()
{
    //初始化
    float *MatA=new float[N*M];
    float *MatB=new float[N*M];
    for(int i=0;i<N;i++)
    {
        for(int j=0;j<M;j++)
        {
            float kkk=rand()%100;
            MatA[i*M+j]=(float)(kkk);
            MatB[i*M+j]=(float)(kkk);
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
    double Time;
    Time = (end.tv_sec - start.tv_sec) * 1e6;
	Time = (Time + end.tv_usec - start.tv_usec) * 1e-6;
    std::cout<<Time<<std::endl;
    //第一组0.00031
    //第二组0.030101
    //第三组0.838292

}
