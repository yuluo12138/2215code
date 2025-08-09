#ifndef  _GLOBAL_H_
#define  _GLOBAL_H_

#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

#include <arpa/inet.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <time.h>
#include <string.h>
#include <dirent.h>

#include <sched.h>
#include<sys/mman.h>


#include "main.h"

#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/msg.h>
#include <getopt.h>
#include <signal.h>
#include <pthread.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <linux/input.h>
#include <linux/types.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/vfs.h>
#include <sys/statfs.h>
#include <sys/select.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <semaphore.h>
#include <dirent.h>
#include <wait.h>
#include <signal.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/un.h>
#include <dirent.h>

#include "./NET/libaio/libaio.h"
#include "./sriolib/rio_mport_lib.h"

#define SRIO_RECOD_PLAflag 0xffc0

#define PORT 0x8008                // 监听端口  短连接端口号暂定0x8008
#define HTPORT 0x8009                // 监听端口  心跳状态长连接暂定端口号0x8009
#define MAX_CLIENTS 10           // 同时处理连接数
#define MAX_PACKET_SIZE 65535    // 最大数据包大小
#define OUTPUT_FILE "tcp_data.log"  // 存储文件名

extern int serverport ;
extern char *serverip;
extern int  RecdCmd ;
extern int Linktype ;

// 全局文件指针，用于存储数据
extern FILE *output_file[RM_MAX_CHAN_NUM] ;//网络通道0-RM_MAX_CHAN_NUM 记录文件指针
extern int file_fd[RM_MAX_CHAN_NUM];
extern const char *interfaces[6];
extern pthread_mutex_t file_mutex[RM_MAX_CHAN_NUM] ;  // 网络通道0-RM_MAX_CHAN_NUM 文件写入互斥锁
extern pthread_mutex_t  filemutex_lock;
extern pthread_mutex_t  handle_cmd_client_mutex;

extern pthread_mutex_t db_mutex[2];

extern sem_t SRIOrec_semid[RM_MAX_CHAN_NUM];	//SRIO记录时等待门铃消息信号量
extern char  func_run_stop[RM_MAX_CHAN_NUM]; //控制回放时线程的开启停止

extern CHAN_INFO_S chaninfo[RM_MAX_CHAN_NUM];//映射网口 和srio 对应的通道号

extern CUSAVE_FILE_INFO current_recd_info[RM_MAX_CHAN_NUM];
extern sem_t      SRIOpback_semid[RM_MAX_CHAN_NUM];//SRIO 回放时等门铃消息信号量

extern PBACKFILE_INFO   cur_back_info;


extern INBSRIOMMP_INFO sriommpinfo[2];//记录通道信息
extern INBSRIOMMP_INFO srioplackinfo[2];//回放通道信息

extern volatile sig_atomic_t rcv_exit[2];
extern volatile sig_atomic_t report_status;


extern RM_BORD_STATUS_S boad_status;//板卡状态消息
extern char replay_flag[2];//回放标志
extern int sendsocket_info[RM_MAX_CHAN_NUM];
extern int payload[5];
extern int palpayload[5];

typedef struct time_diff
{
    time_t s_time;
    time_t e_time;
}time_diff;


struct Hmsgbuf
{
   long mtype;
   NETFILE_RECD_INFO save_data;
   time_diff mtext;
   char endflag;
};




struct RSIOmsgbuf
{
   long mtype;
	UINT64     timestamp; //保存时的时间戳				
    UINT64   length;//保存本帧的长度
     UINT64  endflag;//0x55aa 存储结束
     UINT64  ptraddr;

	
	
};

struct NRmsgbuf
{
   long mtype;
	UINT64     timestamp; //保存时的时间戳				
	UINT64   length;//保存本帧的长度
	UINT64  endflag;//0x55aa 存储结束
	UINT64  ptraddr;
};


typedef struct tagFLPBACK_Info_S
{
    int socket_info;
    char flpback_num;//回放通道,表示从哪个接口出
    char recd_num;//从哪个记录通道拿数据回放
}FLPBACK_INFO_s;

extern int DBsnd_test(int fd, uint32_t rioid, uint16_t dbval,int num);
extern void *recvDoorbellTh(void *arg);
extern void *handle_pback_SRIO_sev(void *arg);
extern void *handle_recode_SRIO_sev(void *arg);
extern void *handle_40G_netcmd_recode(void *arg);
extern void *handle_40G_netcmd_pback(void *arg);
extern void *listen_cmd_interface(void *arg);
extern void *listen_heart_interface(void *arg);
extern void *SRIO_send1(void *arg);
extern  int FileName_read_write(char Fread, char Fwrite, char *filename, unsigned int num);
extern void *handle_40G_netcmd_recode3(void *arg);
extern int init_recode_chan();

#endif
