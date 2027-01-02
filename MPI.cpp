#include <mpi.h>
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

int main(int argc,char ** argv)
{
    MPI_Init(&argc, &argv);
    int rank,size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int rows=N/size;
    int remain=N%size;
    int now_row=rows;
    int start,end;
    int up,down;
    if(rank<remain)
    {
        now_row++;
        start=rank*now_row;
        end=start+now_row;

    }else{
        start=remain*(rows+1)+(rank-remain)*rows;
        end=start+now_row;
    }
    //处理接收，就是交换那个
    if(rank==0)
    {
        up=MPI_PROC_NULL;
        down=rank+1;
    }else if(rank==size-1)
    {
        up=rank-1;
        down=MPI_PROC_NULL;
    }else {
        up=rank-1;
        down=rank+1;
    }
    float* MatA = new float[(now_row+2)*M]();
    float* MatB = new float[(now_row+2)*M]();
    
    //全局发
    float* global = nullptr;
    if(rank==0)
    {
        global=new float[N*M]();
        for(int i=0;i<N;i++)
        {
            for(int j=0;j<M;j++)
            {
                global[i*M+j]=(float)(rand()%100);
            }
        }
    }

    int *counts=new int[size]();
    int *offset = new int[size]();

    int posion=0;
    for(int i=0;i<size;i++)
    {
        int r=rows;
        if(i<remain)r++;
        counts[i]=r*M;
        offset[i]=posion;
        posion+=r*M;
        
    }
    MPI_Scatterv(global, counts, offset, MPI_FLOAT, MatA+M, now_row*M, MPI_FLOAT,0,MPI_COMM_WORLD);

    // for(int i=0;i<N;i++)
    // {
    //     for(int j=0;j<M;j++)
    //     {
    //         MatB[start]=MatA[i*M+j];
    //     }
    // }
    for(int i=0;i<(now_row+2)*M;i++)
    {
        MatB[i]=MatA[i];
    }

    MPI_Barrier(MPI_COMM_WORLD);

    double begin= MPI_Wtime();
    
    for(int i=0;i<T;i++)
    {
        MPI_Sendrecv(&MatA[M], M, MPI_FLOAT, up, 1,&MatA[(now_row+1)*M],M,MPI_FLOAT,down,1,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        //发真实的，收幽灵的
        MPI_Sendrecv(&MatA[now_row*M],M,MPI_FLOAT,down,2,&MatA[0],M,MPI_FLOAT,up,2,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
        
        int x_begin=(rank==0)?2:1;
        int x_end=(rank==size-1?now_row:now_row+1);
        for(int x=x_begin;x<x_end;x++)
        {
            for(int y=1;y<M-1;y++)
            {
                MatB[x*M+y]=MatA[x*M+y]+ax*(MatA[x*M+y-1]-2*MatA[x*M+y]+MatA[x*M+y+1])+ay*(MatA[(x-1)*M+y]-2*MatA[x*M+y]+MatA[(x+1)*M+y]);
            }
        }
        std::swap(MatA,MatB);
    }
    MPI_Barrier(MPI_COMM_WORLD);
    double ed=MPI_Wtime();
    float * result_MPI=new float[N*M]();
    if(rank==0)
    {
        result_MPI=new float[N*M]();
        std::cout<<ed-begin<<std::endl;
    }
    MPI_Gatherv(MatA+M,(now_row)*M,MPI_FLOAT,result_MPI,counts,offset,MPI_FLOAT,0,MPI_COMM_WORLD);
    
    MPI_Finalize();

    if(rank!=0)return 0;



    //串行程序
    MatA=new float[N*M];
    MatB=new float[N*M];
    for(int i=0;i<N;i++)
    {
        for(int j=0;j<M;j++)
        {
            MatA[i*M+j]=(float)global[i*M+j];
            MatB[i*M+j]=(float)global[i*M+j];
        }
    }
    timeval start2,end2;
    gettimeofday(&start2,NULL);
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
    gettimeofday(&end2,NULL);
    float sum=0;
    for(int i=1;i<N-1;i++)
    {
        for(int j=1;j<M-1;j++)
        {
            sum+=(MatA[i*M+j]-result_MPI[i*M+j]);
        }
    }
    std::cout<<sum<<std::endl;
    double Time;
    Time = (end2.tv_sec - start2.tv_sec) * 1e6;
	Time = (Time + end2.tv_usec - start2.tv_usec) * 1e-6;
    std::cout<<Time<<std::endl;
    std::cout<<Time/(ed-begin);
    
// HPC_NP=2 ./remote-run.sh MPI.cpp
// HPC_NP=4 ./remote-run.sh MPI.cpp
// HPC_NP=8 ./remote-run.sh MPI.cpp
// HPC_NP=16 ./remote-run.sh MPI.cpp


// 0.0464779
// 0
// 0.096704
// 2.08064%  


// 0.0534135
// 0
// 0.098241
// 1.83926


// 0.0300094
// 0
// 0.097239
// 3.24028


// 0.0148162
// 0
// 0.098436
// 6.64379


// 0.0154853
// 0
// 0.103012
// 6.65223% 
}