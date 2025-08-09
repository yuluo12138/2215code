#include "global.h"



int serverport = 0x9008;
char *serverip=NULL;
int  RecdCmd = 0;
int Linktype = 0;

// 全局文件指针，用于存储数据
FILE *output_file[RM_MAX_CHAN_NUM] ={NULL} ;//网络通道0-RM_MAX_CHAN_NUM 记录文件指针
int file_fd[RM_MAX_CHAN_NUM] ={-1};
const char *interfaces[6] = {"enp9s0f1d2", "bond0", "enp10s0f1d4", "enp10s0f1d5","enp9s0f0d1","enp9s0f0"};  // 要监听的接口

pthread_mutex_t file_mutex[RM_MAX_CHAN_NUM] ;  // 网络通道0-RM_MAX_CHAN_NUM 文件写入互斥锁
pthread_mutex_t  filemutex_lock;
pthread_mutex_t  handle_cmd_client_mutex;

pthread_mutex_t db_mutex[2];

sem_t SRIOrec_semid[RM_MAX_CHAN_NUM];	//SRIO记录时等待门铃消息信号量
char  func_run_stop[RM_MAX_CHAN_NUM]; //控制回放时线程的开启停止

CHAN_INFO_S chaninfo[RM_MAX_CHAN_NUM];//映射网口 和srio 对应的通道号

CUSAVE_FILE_INFO current_recd_info[RM_MAX_CHAN_NUM];
sem_t      SRIOpback_semid[RM_MAX_CHAN_NUM];//SRIO 回放时等门铃消息信号量

PBACKFILE_INFO   cur_back_info;

int sendsocket_info[RM_MAX_CHAN_NUM]={0,0};

INBSRIOMMP_INFO sriommpinfo[2];//记录通道信息
INBSRIOMMP_INFO srioplackinfo[2];//回放通道信息

volatile sig_atomic_t rcv_exit[2];
volatile sig_atomic_t report_status;


RM_BORD_STATUS_S boad_status;//板卡状态消息
char replay_flag[2]={0x55,0x55};//回放标志
int payload[5];
int palpayload[5];


int FileName_read_write(char Fread, char Fwrite, char *filename, unsigned int num);

static void db_sig_handler(int signum)
{
printf("***db_sig_handler*****\n");
int i = 0;
	switch (signum) {
	case SIGTERM:
		rcv_exit[0] = 1;
		rcv_exit[1] = 1;
		break;
	case SIGINT:
		rcv_exit[0] = 1;
		rcv_exit[1] = 1;
		break;
	case SIGUSR1:
		report_status = 1;
		break;
	}

	 for (i = 0; i < RM_MAX_CHAN_NUM; i++) {
     
        chaninfo[i].recd_chan_num = -1;//当前通道 
        chaninfo[i].ipaddr = 0;;  //IP地址
        chaninfo[i].port = 0;                //端口号
        chaninfo[i].uiSrioID = 0;                //SRIO地址
		chaninfo[i].rec_flag = 0;
		cur_back_info.fileplback_flag[i] = 0;
		cur_back_info.ipaddr[i] = 0;
		cur_back_info.port[i] = 0;
		cur_back_info.DstChan[i] = 0;
		
		file_fd[i] = -1;
		
    }
	  rio_dbrange_disable(sriommpinfo[0].sriofd,0xffff, 0, 0xffff);
	 	 rio_dbrange_disable(sriommpinfo[1].sriofd,0xffff, 0, 0xffff);
}

int FileName_read_write(char Fread, char Fwrite, char *filename, unsigned int num)
{
	
    FILE *fp = NULL;
	char buff[FILENAME_LENGTH];


	if(filename == NULL)
			return -4;
	
	 memset(buff,0,FILENAME_LENGTH);
           
    sprintf(buff, "/%s/%d/savefilename",FISAVEDIR,num);
	pthread_mutex_lock(&filemutex_lock);
    if((fp = fopen(buff, "rb+")) == NULL)
    {
        if((fp = fopen(buff, "wb+")) == NULL)
        {
            printf("open %s failed\n",buff);
			pthread_mutex_unlock(&filemutex_lock);	
            return -1;
        }
    }
	
    if(Fwrite)
    {
    	
		 memset(buff,0,FILENAME_LENGTH);
		sprintf(buff, "%s",filename);
        fseek(fp, 0, SEEK_SET);//SEEK_ENDSEEK_SET
        if(fwrite((void *)buff, FILENAME_LENGTH, 1, fp) != 1)
        {
            printf("open fwrite failed\n");
			pthread_mutex_unlock(&filemutex_lock);	
            return -2;
        }
        fflush(fp);

        fsync(fileno(fp));

        //  fseek(fp, 0, SEEK_SET);
        //  if(fwrite((void *)info, sizeof(DEVICE_INFO), 1, fp) != 1)
        //   {
        //         printf("open fread failed\n");
        //       return -2;
        //  }
        //  fflush(fp);
        // fsync(fileno(fp));
    }
	//printf("File_read_write num = %d\n",num);

    if(Fread)
    {
    	
        fseek(fp, 0, SEEK_SET);
        if(fread((void *)filename, FILENAME_LENGTH, 1, fp) != 1)
        {
            printf("open fread failed\n");
			pthread_mutex_unlock(&filemutex_lock);	
            return -3;
        }
		
        // printf("Fread\n");
    }
    // printf("ld =%d,dbd=%d,bhd=%d\n",info->ld,info->dbd,info->bhd);
    fclose(fp);
#if 1
	 memset(buff,0,FILENAME_LENGTH);
           
    sprintf(buff, "/%s/savefilenameA",FISAVEDIR);
	 int FileName[2];

	 if((FileName[1] = open(buff, O_RDWR, 666)) == -1)
    {
        //若打开失败则重新创建
        if((FileName[1]  = open(buff, O_CREAT | O_RDWR, 666)) == -1)
        {
            printf("open %s ERROR\n",buff)	;
			pthread_mutex_unlock(&filemutex_lock);	
            return -6;
        }
    }
    lseek(FileName[1] , 0L, SEEK_END);
    write(FileName[1] , (char *)filename, FILENAME_LENGTH);
    sync();
    close(FileName[1] );

	 memset(buff,0,FILENAME_LENGTH);
           
    sprintf(buff, "/%s/savefilenameB",FISAVEDIR);
    if((FileName[0] = open(buff, O_RDWR, 666)) == -1)
    {
        //若打开失败则重新创建
        if((FileName[0] = open(buff, O_CREAT | O_RDWR, 666)) == -1)
        {
            printf("open %s ERROR\n",buff)	;
			pthread_mutex_unlock(&filemutex_lock);	
            return -7;
        }
    }
    lseek(FileName[0], 0L, SEEK_END);
    write(FileName[0], (char *)filename, FILENAME_LENGTH);

    sync();
    close(FileName[0]);
	#endif
	pthread_mutex_unlock(&filemutex_lock);	
	return 0;
}

void*sendtest(void *arg)
{
	int ret;
	#if 1
printf("cur_back_info.fileplback_flag[0]=%d\n",cur_back_info.fileplback_flag[0]);
	while((cur_back_info.fileplback_flag[0] == 0));
	sleep(5);
	printf("cur_back_info.fileplback_flag[0]=%d\n",cur_back_info.fileplback_flag[0]);

	int page_size = getpagesize();
	char *buf_ptr;
		ret = posix_memalign((void**)&buf_ptr, page_size, NET_FRAME_MAX_LEN);
		if(ret)
		{
			printf("posix_memalign failed err=%d\n", ret);	
		}
char buf[NET_FRAME_MAX_LEN];


	int sriofd0 = rio_mport_open(0, 0);
	if (sriommpinfo[0].sriofd < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",0, errno);
	}

	printf("1\n");
	int sriofd1 = rio_mport_open(1, 0);
	if (sriommpinfo[1].sriofd < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",1, errno);
	}
	printf("2\n");
	UINT16 dbinfo = SRIO_RECOD_PLAflag+1+2;

	while(cur_back_info.fileplback_flag[0])
	{
		
		ret =rio_dma_write(sriofd1, 42, 0xc0400000,(char*)buf_ptr, NET_FRAME_MAX_LEN,  RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);// RIO_EXCHANGE_S_NWRITE RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
		if (ret < 0) {
		        printf("rio_dma_write send dma error\n");
			}
		DBsnd_test(sriofd1,42,dbinfo,1);

		sem_wait(&SRIOpback_semid[1]);//SRIOpback_semid
	}
	free(buf_ptr);
	close(sriofd0);
	close(sriofd1);
	#endif
}

int main()
{

	struct statfs diskInfo;
	unsigned long long freespace = 0;
	unsigned long long totalBlocks = 0;
	unsigned long long freeDisk = 0;
	statfs(FISAVEDIR, &diskInfo);//可以sfs.f_blocks/1024×f_bsize/1024=MB单位）

	totalBlocks = diskInfo.f_bsize;
	freeDisk = diskInfo.f_bfree * totalBlocks;


	pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性

	boad_status.uiAllSize = (diskInfo.f_blocks/1024*diskInfo.f_bsize/1024/1024);
	boad_status.uiRemainedSize = freeDisk/1024/1024/1024;

	printf("freeDisk = %lld G,all=%lld G\n",boad_status.uiRemainedSize,boad_status.uiAllSize);
/*
	if(boad_status.uiAllSize < 10)//10000
	{
		printf("RAID err ,md0 err\n");
		return 0;
	}
*/
	int i = 0 ;  

 //  Delete_File();
    for (i = 0; i < RM_MAX_CHAN_NUM; i++) {
        pthread_mutex_init(&file_mutex[i], NULL);//初始化互斥锁
        output_file[i] = NULL;//初始化文件指针
        func_run_stop[i] = 0;
        sem_init(&SRIOrec_semid[i],0,0);//初始化信号量
        chaninfo[i].recd_chan_num = -1;//当前通道 
        chaninfo[i].ipaddr = 0;;  //IP地址
        chaninfo[i].port = 0;                //端口号
        chaninfo[i].uiSrioID = 0;                //SRIO地址

		cur_back_info.fileplback_flag[i] = 0;
		cur_back_info.ipaddr[i] = 0;
		cur_back_info.port[i] = 0;
		cur_back_info.DstChan[i] = -1;
		cur_back_info.rechan[i] = -1;
		cur_back_info.srioOffset[i] = 0;
		sem_init(&SRIOpback_semid[i],0,0);
		
		sendsocket_info[i] = 0;
		
		file_fd[i] = -1;
		
    }
	
	pthread_mutex_init(&filemutex_lock, NULL);
	pthread_mutex_init(&handle_cmd_client_mutex, NULL);

	pthread_mutex_init(&db_mutex[0], NULL);
	pthread_mutex_init(&db_mutex[1], NULL);
	memset(current_recd_info,0,sizeof(CUSAVE_FILE_INFO)*RM_MAX_CHAN_NUM);
	init_recode_chan();
printf("0\n");

	sriommpinfo[0].sriofd = rio_mport_open(0, 0);
	if (sriommpinfo[0].sriofd < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",0, errno);
	}

	printf("1\n");
	sriommpinfo[1].sriofd = rio_mport_open(1, 0);
	if (sriommpinfo[1].sriofd < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",1, errno);
	}
	printf("2\n");

	struct rio_mport_properties prop;
	if (!rio_query_mport(sriommpinfo[0].sriofd, &prop)) {
		display_mport_info(&prop);

		if (prop.link_speed == 0) {
			printf("SRIO link is down. Test aborted.\n");
		}
	}
	if (!rio_query_mport(sriommpinfo[1].sriofd, &prop)) {
		display_mport_info(&prop);

		if (prop.link_speed == 0) {
			printf("SRIO link is down. Test aborted.\n");
		}
	}

	rio_destid_set(sriommpinfo[0].sriofd,CAO_WEI_HAO*4+1);
	rio_destid_set(sriommpinfo[1].sriofd,CAO_WEI_HAO*4+2);

	uint32_t ddata=0;
	rio_lcfg_read(sriommpinfo[0].sriofd, 0x1250, sizeof(uint32_t), &ddata);
	printf("ddata=%x,%x\n",ddata,ddata&0xfffffffb);
	rio_lcfg_write(sriommpinfo[0].sriofd,  0x1250, sizeof(uint32_t), (ddata&0xfffffffb));
	rio_lcfg_read(sriommpinfo[0].sriofd, 0x1250, sizeof(uint32_t), &ddata);
	printf("ddata=%x\n",ddata);

	rio_lcfg_write(sriommpinfo[1].sriofd,  0x1250, sizeof(uint32_t), (ddata&0xfffffffb));
	rio_lcfg_read(sriommpinfo[1].sriofd, 0x1250, sizeof(uint32_t), &ddata);
	printf("ddata=%x\n",ddata);
	chaninfo[0].uiSrioID = CAO_WEI_HAO*4+1;
	chaninfo[1].uiSrioID = CAO_WEI_HAO*4+2;
	printf("3\n");

	sriommpinfo[0].loc_addr = 0;
	sriommpinfo[0].ib_size = SRIO_FRAME_MAX_LEN;
	sriommpinfo[0].ob_size = SRIO_FRAME_MAX_LEN;
	sriommpinfo[0].ibmap = NULL;
	sriommpinfo[0].rec_flag = 0;
	sriommpinfo[0].rio_base = 0;
	sriommpinfo[0].rio_inbase = 0;
	

	sriommpinfo[1].loc_addr = 0;
	sriommpinfo[1].ib_size = SRIO_FRAME_MAX_LEN;
	sriommpinfo[1].ob_size = SRIO_FRAME_MAX_LEN;
	sriommpinfo[1].ibmap = NULL;
	sriommpinfo[1].rec_flag = 0;
	sriommpinfo[1].rio_base = 0;
	sriommpinfo[1].rio_inbase = 0;
	printf("4\n");

	
	signal(SIGINT, db_sig_handler);
	signal(SIGTERM, db_sig_handler);
	signal(SIGUSR1, db_sig_handler);
	rio_set_event_mask(sriommpinfo[0].sriofd, RIO_DOORBELL);
	rio_set_event_mask(sriommpinfo[1].sriofd, RIO_DOORBELL);

	int ret = rio_dbrange_enable(sriommpinfo[0].sriofd,0xffff , 0, 0xffff);//0xffffffff
	if (ret) {
		printf("Failed to enable DB range, err=%d\n", ret);
	}
	ret = rio_dbrange_enable(sriommpinfo[1].sriofd, 0xffff, 0, 0xffff);
	if (ret) {
		printf("Failed to enable DB range, err=%d\n", ret);
	}


	

	
	pthread_t interface_cmd_threads;
	if (pthread_create(&interface_cmd_threads, NULL, listen_cmd_interface, NULL) != 0) {
            perror("pthread_create");
           exit(EXIT_FAILURE);
		}
		pthread_t interface_heart_threads;
	if (pthread_create(&interface_heart_threads, NULL, listen_heart_interface, NULL) != 0) {
            perror("pthread_create");
           exit(EXIT_FAILURE);
		}
	printf("6\n");

	pthread_t recvDoorbellTht_threads;
	char ch0ne=0;
	if (pthread_create(&recvDoorbellTht_threads, NULL, recvDoorbellTh, &ch0ne) != 0) {
            perror("pthread_create");
           exit(EXIT_FAILURE);
		}
	pthread_t recvDoorbellTht1_threads;
	char ch0ne1=1;
	if (pthread_create(&recvDoorbellTht1_threads, NULL, recvDoorbellTh, &ch0ne1) != 0) {
            perror("pthread_create");
           exit(EXIT_FAILURE);
		}

	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(1, &mask); // 将CPU1添加到集合中

	if (pthread_setaffinity_np(recvDoorbellTht_threads, sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(2, &mask); // 将CPU1添加到集合中
	
	if (pthread_setaffinity_np(recvDoorbellTht1_threads, sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}
#if 0
	pthread_t sendtestth;
	if (pthread_create(&sendtestth, &b, sendtest, NULL) != 0) {
            perror("pthread_create");
           exit(EXIT_FAILURE);
		}
#endif
	pthread_join(recvDoorbellTht_threads, NULL);
	pthread_join(recvDoorbellTht1_threads, NULL);


	pthread_join(interface_cmd_threads, NULL);
	pthread_join(interface_heart_threads, NULL);
	rio_dbrange_disable(sriommpinfo[0].sriofd,0xffff, 0, 0xffff);
	rio_dbrange_disable(sriommpinfo[1].sriofd,0xffff, 0, 0xffff);
   
  	close(sriommpinfo[0].sriofd);
	close(sriommpinfo[1].sriofd);
    return 0;
}


