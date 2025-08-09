#include "../global.h"

int DBsnd_test(int fd, uint32_t rioid, uint16_t dbval,int num);
void *recvDoorbellTh(void *arg);
void *handle_pback_SRIO_sev(void *arg);
void *SRIO_send1(void *arg);


int DBsnd_test(int fd, uint32_t rioid, uint16_t dbval,int num)
{
	 pthread_mutex_lock(&db_mutex[num]);
	struct rio_event evt;

	struct timeval tv;
	gettimeofday(&tv, NULL); // 获取当前时间
			
	int ret = 0;
						
	evt.header = RIO_DOORBELL;
	evt.u.doorbell.rioid = rioid;
	evt.u.doorbell.payload = dbval;
	//printf("num=%d,tv.tv_usec=%ld us,tv.tv_sec=%d s\n",num, tv.tv_usec,tv.tv_sec);

	ret = write(fd, &evt, sizeof(evt));
	
	if (ret < 0)
		{
		printf("Write DB event failed, err=%d,num=%d,dbval=%x\n", errno,num,dbval);
		perror("Write DB event failed");
		}
	else
		ret = 0;
	//usleep(700);
	//usleep(1000);
	pthread_mutex_unlock(&db_mutex[num]);
	
	return ret;
}
void *recvDoorbellTh(void *arg)
{
	int ret = 0;
	struct rio_event evt;
	char chan_num = *(char *)arg;
	printf("recvDoorbellTh chan = %d\n",chan_num);
	// 文件描述符集合
	fd_set read_fds;
	int max_fd;
	int activity;
	struct timeval timeout; // 超时设置
	// 设置超时时间
	timeout.tv_sec = 1;
	timeout.tv_usec = 1;//1000;//1ms
	int i = 0;
	while ((!rcv_exit[0]))
	{

		 // 每次循环重新初始化文件描述符集合
        FD_ZERO(&read_fds);

        // 添加监听套接字到集合
       
       
        FD_SET(sriommpinfo[chan_num].sriofd, &read_fds);
        max_fd = sriommpinfo[chan_num].sriofd;

		  activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("Select error");
            break;
        }

        // 如果超时，继续等待
        if (activity == 0) {
		//	 printf("rec_flag=%d,chan_num=%d!\n",chaninfo[chan_num].rec_flag,chan_num);
            continue;
        }
		
		 if (FD_ISSET(sriommpinfo[chan_num].sriofd, &read_fds))
		 {
			ret = read(sriommpinfo[chan_num].sriofd, &evt, sizeof(struct rio_event));
			if (ret < 0) {
				if (errno == EAGAIN)
					continue;
				else {
					printf("Failed to read event, err=%d\n", errno);
					break;
				}
			}
			if (evt.header != RIO_DOORBELL)
			{
				continue;
			}
			else
			{//printf("recvDoorbell  evt.header =%d,evt.u.doorbell.rioid=%d,srioId=%d,chan_num=%d,payload=%x\n",evt.header,evt.u.doorbell.rioid,sriommpinfo[chan_num].srioId ,chan_num,evt.u.doorbell.payload);
			
			//	if(evt.u.doorbell.rioid == sriommpinfo[chan_num].srioId)
				if(evt.u.doorbell.payload == SRIO_RECOD_PLAflag)//记录1
				{
				//printf("SRIOrec_semid[%d]\n",chan_num);
					payload[chan_num] = evt.u.doorbell.payload;
					sem_post(&SRIOrec_semid[chan_num]);
				}
				else if(evt.u.doorbell.payload == (SRIO_RECOD_PLAflag+1))//记录2
				{
				//printf("SRIOrec_semid[%d]\n",chan_num);
					payload[chan_num] = evt.u.doorbell.payload;
					sem_post(&SRIOrec_semid[chan_num]);
				}
				else if(evt.u.doorbell.payload == (SRIO_RECOD_PLAflag+2))//回放1		
				{
			//	printf("SRIOrec_semid[%d]\n",chan_num);
					palpayload[chan_num] = evt.u.doorbell.payload;
					sem_post(&SRIOpback_semid[chan_num]);
				}
				else if(evt.u.doorbell.payload == (SRIO_RECOD_PLAflag+3))//回放2		
				{
			//	printf("SRIOrec_semid[%d]\n",chan_num);
					palpayload[chan_num] = evt.u.doorbell.payload;
					sem_post(&SRIOpback_semid[chan_num]);
				}
				/*else 
				{
						
				
					for(i = 0; i < RM_MAX_CHAN_NUM; i++)
					{
						
							if(cur_back_info.mode[i] == 0)
							{
								if(cur_back_info.fileplback_flag[i] == 1)
								{
									if(evt.u.doorbell.rioid  == cur_back_info.DstChan[i])
									{
										sem_post(&SRIOpback_semid[i]);
									}
								}
							}
				
					}
				}*/
			}
		 }
	}
	 printf("FrecvDoorbellTh over\n");

	 rio_dbrange_disable(sriommpinfo[chan_num].sriofd,0xffff, 0, 0xffff);
	return NULL;
}



void *SRIO_send1(void *arg)
{
	NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;
	UINT16 dbinfo=0;
	int ret;
		int recdnum = 0;
	time_diff mtext;
	time_t diff;
	int msgqid;
	key_t key;
	pthread_t record_thread;
	struct timespec start,end;
	UINT64 timediff= 0;
	struct RSIOmsgbuf sbuf;
	 key = ftok(".", chandata->recd_chan_num+50);
	msgqid = msgget(key, 0666 | IPC_CREAT);

	int sriofd =  rio_mport_open(chandata->uiDstChan, 0);
	
	/*cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(14, &mask); // 将CPU1添加到集合中

	nice(-19);
	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/
		printf("--pthread_create2 key=%d,chan_num=%d,uiDstChan=%d \n",key,chandata->recd_chan_num,chandata->uiDstChan);
	while((!rcv_exit[0]))//cur_back_info.fileplback_flag[chandata->pback_flag]&&(
	{	
		ret = msgrcv(msgqid, &sbuf, sizeof( struct RSIOmsgbuf), 0, 0);
		if(ret == -1)
		{
			perror("msgrcv err");
			printf("Error: %s\n",strerror(errno));
			msgqid = msgget(key, 0666 | IPC_CREAT);
			continue;
		}
		recdnum++;
		//printf("--recdnum=%d,rbuf.endflag=%x,%x,ret=%d\n",recdnum,sbuf.endflag,sbuf.ptraddr,ret);
		if(sbuf.endflag == 0x55aa)
		{
		printf("rbuf.endflag=%x\n",sbuf.endflag);
			break;
		}
		else if(sbuf.endflag == 0xaa55)
		{

		}
		else
		{
			printf("err  rbuf.endflag=%x,recdnum=%d\n",sbuf.endflag,recdnum);
			continue;
		}
		if(sbuf.length != NET_FRAME_MAX_LEN)
		{
			printf("err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);
		}
		if(replay_flag[chandata->uiDstChan] == 0xaa)
		{
	//	if(current_recd_info[chandata->recd_chan_num].filesave_flag == 0)//表示正在记录
		{
			//time(&mtext.s_time);
			clock_gettime(CLOCK_MONOTONIC, &start);
			//ret =rio_dma_write(sriommpinfo[chandata->uiDstChan].sriofd, chandata->sPbackDspInfo.srioId, chandata->srioOffset,(char*)sbuf.ptraddr, sbuf.length,  RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);//RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
			ret =rio_dma_write(sriofd, chandata->sPbackDspInfo.srioId, chandata->srioOffset,(char*)sbuf.ptraddr, sbuf.length,	RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);// RIO_EXCHANGE_S_NWRITE RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
			
			if (ret < 0) {
	                printf("rio_dma_write send dma error\n");
				}
			clock_gettime(CLOCK_MONOTONIC, &end);
			timediff = end.tv_nsec - start.tv_nsec;
			if((((char*)sbuf.ptraddr)[0]!=0xea)||(((char*)sbuf.ptraddr)[1]!=0xea)||(((char*)sbuf.ptraddr)[2]!=0xea)||(((char*)sbuf.ptraddr)[3])!=0xea)
			printf("recdnum=%x,sbuf.ptraddr=%x,head=0x%x%x%x%x,tail=0x%x%x%x%x\n",recdnum,sbuf.ptraddr,((char*)sbuf.ptraddr)[0],((char*)sbuf.ptraddr)[1],((char*)sbuf.ptraddr)[2],((char*)sbuf.ptraddr)[3],((char*)sbuf.ptraddr)[sbuf.length-4],((char*)sbuf.ptraddr)[sbuf.length-3],((char*)sbuf.ptraddr)[sbuf.length-2],((char*)sbuf.ptraddr)[sbuf.length-1]);
			//time(&mtext.e_time);
			//diff = mtext.e_time - mtext.s_time;
			// printf("rio_dma_write send dma timediff=%dns,%ds\n",timediff,end.tv_sec - start.tv_sec);
		}
		dbinfo = SRIO_RECOD_PLAflag+chandata->uiDstChan+2;
		//printf("chandata->uiDstChan=%d,dbinfo=%x,chandata->srioOffset=%x,chandata->sPbackDspInfo.srioId=%d\n",chandata->uiDstChan,dbinfo,chandata->srioOffset,chandata->sPbackDspInfo.srioId);
		
	 	//do_dbsnd_test(sriommpinfo[chandata->uiDstChan].sriofd,chandata->sPbackDspInfo.srioId,dbinfo);
	 	//DBsnd_test(sriommpinfo[chandata->uiDstChan].sriofd,chandata->sPbackDspInfo.srioId,dbinfo,chandata->uiDstChan);
		//recvDoorbell(&chandata->uiDstChan);
		DBsnd_test(sriofd,chandata->sPbackDspInfo.srioId,dbinfo,chandata->uiDstChan);
		
		sem_wait(&SRIOpback_semid[chandata->uiDstChan]);//SRIOpback_semid
		
		}
		
		
	
	//sleep(1);
			if (munmap((void *)sbuf.ptraddr, NET_FRAME_MAX_LEN))
				perror("munmap");		
		//free((char*)sbuf.ptraddr);
		sbuf.ptraddr = 0;//NULL;
		sbuf.endflag = 0;
	}
	
	free(arg);	
}

void*sendtest1(void *arg)
{

	NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;
	struct NRmsgbuf sbuf;
	int msgqid;
	key_t key;
	int ret;
	 int recdnum = 0;
	#if 1
printf("cur_back_info.fileplback_flag[0]=%d\n",cur_back_info.fileplback_flag[0]);
	while((cur_back_info.fileplback_flag[0] == 0));
	sleep(2);
	printf("cur_back_info.fileplback_flag[0]=%d\n",cur_back_info.fileplback_flag[0]);

	int page_size = getpagesize();
	char *buf_ptr;
		ret = posix_memalign((void **)&buf_ptr, page_size, NET_FRAME_MAX_LEN);
		if(ret)
		{
			printf("posix_memalign failed err=%d\n", ret);	
		}
char buf[NET_FRAME_MAX_LEN];


	int sriofd0 = rio_mport_open(0, 0);
	if (sriofd0 < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",0, errno);
	}

	printf("1\n");
	int sriofd1 = rio_mport_open(1, 0);
	if (sriofd1 < 0) {
		printf("OBW Test: unable to open mport%d device err=%d\n",1, errno);
	}
	printf("2\n");
	UINT16 dbinfo = SRIO_RECOD_PLAflag+1+2;


	 key = ftok(".", chandata->recd_chan_num+90);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	
	while(cur_back_info.fileplback_flag[0])
	{

		ret = msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
		if(ret == -1)
		{
			perror("msgrcv err");
			printf("Error: %s\n",strerror(errno));
			msgqid = msgget(key, 0666 | IPC_CREAT);
			continue;
		}
		#if 1
			//recdnum++;
	#endif
		//printf("--recdnum=%d,rbuf.endflag=%x,%x,ret=%d\n",recdnum,sbuf.endflag,sbuf.ptraddr,ret);
		if(sbuf.endflag == 0x55aa)
		{
		printf("rbuf.endflag=%x\n",sbuf.endflag);
			break;
		}
		else if(sbuf.endflag == 0xaa55)
		{

		}
		else
		{
			printf("err  rbuf.endflag=%x,recdnum=%d\n",sbuf.endflag,recdnum);
			continue;
		}
		
		if(sbuf.length != NET_FRAME_MAX_LEN)
		{
			sbuf.length = NET_FRAME_MAX_LEN;
			printf("err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);
		}

		
		ret =rio_dma_write(sriofd1, 42, 0xc0400000,(char*)buf_ptr, NET_FRAME_MAX_LEN,  RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);// RIO_EXCHANGE_S_NWRITE RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
		if (ret < 0) {
		        printf("rio_dma_write send dma error\n");
			}
		//printf("1err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);
		DBsnd_test(sriofd1,42,dbinfo,1);
		//printf("2err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);

		sem_wait(&SRIOpback_semid[1]);//SRIOpback_semid

		
		//printf("3err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);

		free((char*)sbuf.ptraddr);
		sbuf.ptraddr = 0;
		sbuf.endflag = 0;
	}
	free(buf_ptr);
	close(sriofd0);
	close(sriofd1);
	#endif
}



void *SRIO_send(void *arg)
{
	NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;
	UINT16 dbinfo=0;
	int ret;
		int recdnum = 0;
	time_diff mtext;
	time_t diff;
	int msgqid;
	key_t key;
	pthread_t record_thread;
	struct timespec start,end;
	UINT64 timediff= 0;
	struct NRmsgbuf sbuf;
	 key = ftok(".", chandata->recd_chan_num+90);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chandata->recd_chan_num+11, &mask); // 将CPU1添加到集合中


	int sriofd =  rio_mport_open(chandata->uiDstChan, 0);

	//nice(-19);
	/*if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/
		printf("--pthread_create1 key=%d,chan_num=%d,uiDstChan=%d,chandata->pback_flag=%d,sriofd=%d\n",key,chandata->recd_chan_num,chandata->uiDstChan,chandata->pback_flag,sriofd);
	while(cur_back_info.fileplback_flag[chandata->pback_flag]&&(!rcv_exit[0]))
	{	
		ret = msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
		if(ret == -1)
		{
			perror("msgrcv err");
			printf("Error: %s\n",strerror(errno));
			msgqid = msgget(key, 0666 | IPC_CREAT);
			continue;
		}
	//	recdnum++;
		//printf("--recdnum=%d,rbuf.endflag=%x,%x,ret=%d\n",recdnum,sbuf.endflag,sbuf.ptraddr,ret);
		if(sbuf.endflag == 0x55aa)
		{
		printf("rbuf.endflag=%x\n",sbuf.endflag);
			break;
		}
		else if(sbuf.endflag == 0xaa55)
		{

		}
		else
		{
			printf("err  rbuf.endflag=%x,recdnum=%d\n",sbuf.endflag,recdnum);
			continue;
		}
		if(sbuf.length != NET_FRAME_MAX_LEN)
		{
			printf("err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);
		}
	
		
		if(cur_back_info.fileplback_flag[chandata->pback_flag] == 1)//表示正在记录
		{
			//time(&mtext.s_time);
		//	clock_gettime(CLOCK_MONOTONIC, &start);
			// pthread_mutex_lock(&db_mutex[chandata->uiDstChan]);
			//printf("0-uiDstChan=%d,srioId=%x,chandata->srioOffset=%x\n",chandata->uiDstChan,chandata->sPbackDspInfo.srioId,chandata->srioOffset);
		//	printf("id=%x,offet=%x,wty=%d,RIO_TRANSFER_SYNC=%d,sbuf.ptraddr=%x",chandata->sPbackDspInfo.srioId,chandata->srioOffset,RIO_EXCHANGE_NWRITE,RIO_TRANSFER_SYNC,sbuf.ptraddr);
		//	ret =rio_dma_write(sriommpinfo[chandata->uiDstChan].sriofd, chandata->sPbackDspInfo.srioId, chandata->srioOffset,(char*)sbuf.ptraddr, sbuf.length,  RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);// RIO_EXCHANGE_S_NWRITE RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
			//sriofd =  rio_mport_open(chandata->uiDstChan, 0);
			
			ret = rio_dma_write(sriofd,chandata->sPbackDspInfo.srioId, chandata->srioOffset,(void*)sbuf.ptraddr, sbuf.length,	RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);// RIO_EXCHANGE_S_NWRITE RIO_TRANSFER_ASYNC  RIO_TRANSFER_SYNC
			 if(ret < 0) 
		 	{
                printf("rio_dma_write send dma error\n");
				cur_back_info.fileplback_flag[chandata->pback_flag] = 0;
			}

			//printf("1-uiDstChan=%d,srioId=%x,chandata->srioOffset=%x\n",chandata->uiDstChan,chandata->sPbackDspInfo.srioId,chandata->srioOffset);
			
			//pthread_mutex_unlock(&db_mutex[chandata->uiDstChan]);
			//clock_gettime(CLOCK_MONOTONIC, &end);
			//timediff = end.tv_nsec - start.tv_nsec;
			if((((char*)sbuf.ptraddr)[0]!=0xea)||(((char*)sbuf.ptraddr)[1]!=0xea)||(((char*)sbuf.ptraddr)[2]!=0xea)||(((char*)sbuf.ptraddr)[3])!=0xea)
			printf("recdnum=%x,sbuf.ptraddr=%x,head=0x%x%x%x%x,tail=0x%x%x%x%x\n",recdnum,sbuf.ptraddr,((char*)sbuf.ptraddr)[0],((char*)sbuf.ptraddr)[1],((char*)sbuf.ptraddr)[2],((char*)sbuf.ptraddr)[3],((char*)sbuf.ptraddr)[sbuf.length-4],((char*)sbuf.ptraddr)[sbuf.length-3],((char*)sbuf.ptraddr)[sbuf.length-2],((char*)sbuf.ptraddr)[sbuf.length-1]);
			//time(&mtext.e_time);
			//diff = mtext.e_time - mtext.s_time;
			// printf("rio_dma_write send dma timediff=%dns,%ds\n",timediff,end.tv_sec - start.tv_sec);
		
		dbinfo = SRIO_RECOD_PLAflag+chandata->uiDstChan+2;
	//	printf("chandata->uiDstChan=%d,dbinfo=%x,chandata->srioOffset=%x,chandata->sPbackDspInfo.srioId=%d,plback_data.length=%x\n",chandata->uiDstChan,dbinfo,chandata->srioOffset,chandata->sPbackDspInfo.srioId,plback_data.length);
		
	 	//do_dbsnd_test(sriommpinfo[chandata->uiDstChan].sriofd,chandata->sPbackDspInfo.srioId,dbinfo);
	 	//DBsnd_test(sriommpinfo[chandata->uiDstChan].sriofd,chandata->sPbackDspInfo.srioId,dbinfo,chandata->uiDstChan);
		//recvDoorbell(&chandata->uiDstChan);
		printf("sriofd=%x,srioId=%x,dbinfo=%x,uiDstChan=%x,ptraddr=%x\n",sriofd,chandata->sPbackDspInfo.srioId,dbinfo,chandata->uiDstChan,sbuf.ptraddr);
		DBsnd_test(sriofd,chandata->sPbackDspInfo.srioId,dbinfo,chandata->uiDstChan);
		
		sem_wait(&SRIOpback_semid[chandata->uiDstChan]);//SRIOpback_semid
	//	close(sriofd);
		}
		
				
		free((char*)sbuf.ptraddr);
		sbuf.ptraddr = 0;
		sbuf.endflag = 0;
	}
	
		//close(sriofd);
}

void *handle_pback_SRIO_sev(void *arg) {
   
    NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;//通过回放信息 解析出回放通道
   
  //	SRIOFILE_RECD_INFO plback_data;
    FILE *fp = NULL;
  	int  fdtest=-1;
	UINT64 offsetnum = 0;//current_recd_info[chandata->recd_chan_num].num_offset;
	UINT32			SendFrameCount = 0;//记录发送多少帧数据 
	UINT64     jl_timestamp[2]= {0,0};
	UINT64     wj_timestamp[2]= {0,0};
	char filename[FILENAME_LENGTH];
	UINT64     sendfile_num = 0;//记录发送总的文件长度
	int ret = 0;
	UINT64    flocal_frame = 0;//当前帧在文件中的位置
	UINT16 dbinfo=0;
	
	UINT64 filebuf_loc=0; //记录filebuf当前读取的位置
	char  *filebuf= NULL;
	struct stat f_stat;
	
	struct timeval tv;

	time_diff mtext;
	char testtflag = 0;
	time_t diff;
	float rate;
	UINT64 fileoffset = 0;
	UINT64 sigframelen=0;
		char *ptr = NULL; 
	/* send_cmd.uiHead = HEAD;
     send_cmd.uiEnd = TAIL;
     send_cmd.uiLen = sizeof(RM_CMD_REQ_S);
   
     send_cmd.uiCmdID = RM_FLPBACK;*///RM_MODULESTATUS;/*心跳*/

	printf("offsetnum=%d,%d,handle_pback_SRIO_sev  filesave_flag=%d,recd_chan_num=%d\n",current_recd_info[chandata->recd_chan_num].sum_num_offset,offsetnum,current_recd_info[chandata->recd_chan_num].filesave_flag,chandata->recd_chan_num);
	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chandata->recd_chan_num+12, &mask); // 将CPU1添加到集合中
	
/*	nice(-19);
	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/

	//sleep(3);

	key_t key;
	int msgqid;
	pthread_t record_thread;
	struct NRmsgbuf sbuf;
	key = ftok(".", chandata->recd_chan_num+90);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	msgctl(msgqid,IPC_RMID,NULL);
	
	msgqid = msgget(key, 0666 | IPC_CREAT);
	sbuf.mtype = 1;
	sbuf.endflag = 0;
	if (pthread_create(&record_thread, NULL, sendtest1, arg) != 0) {
		  perror("pthread_create");   
	  }
	struct msqid_ds status;

	
	msgctl(msgqid,IPC_STAT,&status);

	status.msg_qbytes = 2000000000;//924288000;
	msgctl(msgqid,IPC_SET,&status);
	msgctl(msgqid,IPC_STAT,&status);
	printf("--pthread_create1 key=%d,chan_num=%d \n",key,chandata->recd_chan_num);
   	int page_size = getpagesize();
	char sdmode = 0; //实时发送 还是发送最近的一个文件  根据当前是否在记录确定 0  实时发送 1 发送最近存的文件
	if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
	{
		
	 
		sdmode = 0;
		flocal_frame = current_recd_info[chandata->recd_chan_num].local_frame;
		offsetnum = current_recd_info[chandata->recd_chan_num].num_offset;
		printf("offsetnum=%d,%d,handle_pback_SRIO_sev  filesave_flag=%d,recd_chan_num=%d\n",current_recd_info[chandata->recd_chan_num].sum_num_offset,offsetnum,current_recd_info[chandata->recd_chan_num].filesave_flag,chandata->recd_chan_num);
	
	}
	else
	{
		sdmode = 1;
		memset(filename,0,FILENAME_LENGTH);
		FileName_read_write(1,0,filename,chandata->recd_chan_num);
		/*stat(filename,&f_stat);
		if(filebuf != NULL)
		{
			free(filebuf);
			filebuf = NULL;
		}
		
		filebuf = malloc(f_stat.st_size);
		 if(fp == NULL)
        {
                // 打开输出文件
            fp = fopen(filename, "rb+");
            if (!fp) {
                perror("fopen");
               
            }
			 if(fread((void *)filebuf, f_stat.st_size, 1, fp) != 1)
	        {
	            printf("open fread failed\n");
				
	        }
			 fclose(fp);
			 fp=NULL;
        }*/
		printf("filename=%s,chan_num=%d\n",filename,chandata->recd_chan_num);
	}
//	char     recbuf[NET_FRAME_MAX_LEN];
	
	 while(cur_back_info.fileplback_flag[chandata->pback_flag]&&(!rcv_exit[0]))
	 {
		 
		if(sdmode == 0)
		{
			
			
		}
		else //表示停止记录
		{
			#if 0
			 if(fp == NULL)
            {
                    // 打开输出文件
                fp = fopen(filename, "rb+");
                if (!fp) {
                    perror("fopen");
                    break;
                }

            }
			 if(ptr == NULL)
			ptr=malloc(NET_FRAME_MAX_LEN);
			 //fseeko(fp, (off_t)(((offsetnum)*NET_FRAME_MAX_LEN)), SEEK_SET); 
		/*	 if(fread((void *)&sbuf.timestamp, 3*sizeof(UINT64), 1, fp) != 1)
	        {
	            printf("open fread failed\n");
				  break;
	            
	        }
			 if(sbuf.endflag == 0x55aa)
			 {
				break;
			 }
			 */
			 sbuf.length = NET_FRAME_MAX_LEN;
			// printf("0 timestamp=%lu,length=%d\n",plback_data.timestamp,plback_data.length);
	        if(fread((void *)ptr, sbuf.length, 1, fp) != 1)
	        {
	            printf("open fread failed\n");
				  break;
	            
	        }
			offsetnum++;
		//	if(ptr[0]!=0xea)
		//	printf("len=%x,offsetnum=%d,head=0x%x%x%x%x,tail=0x%x%x%x%x\n",((offsetnum)*NET_FRAME_MAX_LEN),offsetnum,ptr[0],ptr[1],ptr[2],ptr[3],ptr[NET_FRAME_MAX_LEN-4],ptr[NET_FRAME_MAX_LEN-3],ptr[NET_FRAME_MAX_LEN-2],ptr[NET_FRAME_MAX_LEN-1]);
	      //  printf("1timestamp=%lu,length=%d\n",plback_data.timestamp,plback_data.length);
			#else
			if(fdtest == -1)
			{
				fdtest = open(filename, O_RDONLY, 666) ;
				if (fdtest<0) {
                    perror("fopen");
                    break;
                }
			}

			
			 if(ptr == NULL)
			 {
				ret = posix_memalign((void**)&ptr, page_size, NET_FRAME_MAX_LEN);
				if(ret)
				{
					printf("posix_memalign failed err=%d\n", ret);	
				}
			 }
			// if(ptr == NULL)
			//ptr=malloc(NET_FRAME_MAX_LEN);
			 //lseek(fdtest,(((offsetnum)*NET_FRAME_MAX_LEN)), SEEK_SET);
			 offsetnum++;
			  sbuf.length = NET_FRAME_MAX_LEN;
			// printf("0 timestamp=%lu,length=%d\n",plback_data.timestamp,plback_data.length);
	        if(read(fdtest,(void *)ptr, sbuf.length) <= 0)
	        {
	            printf("open read failed\n");
				  break;
	            
	        }
			#endif
	    //    printf("1timestamp=%lu,length=%d\n",plback_data.timestamp,plback_data.length);
			 
		}
#if 0		
		if(chandata->uiPbackMode == ORIGIN)//原样回放
		{
			 gettimeofday(&tv, NULL); // 获取当前时间
       		jl_timestamp[0] = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
       
			if(SendFrameCount == 0)//第一帧 记录帧的时间
			{
				wj_timestamp[0] = plback_data.timestamp;
				wj_timestamp[1] = plback_data.timestamp;

				jl_timestamp[1] =  jl_timestamp[0];
			}
			else
			{
				wj_timestamp[1] = wj_timestamp[0];
				wj_timestamp[0] = plback_data.timestamp;
			}
			printf("%lu,%lu,%lu,%lu,%lu,%lu\n",jl_timestamp[0],jl_timestamp[1],wj_timestamp[0],wj_timestamp[1],(jl_timestamp[0] - jl_timestamp[1]), (wj_timestamp[0] - wj_timestamp[1]));
			while((jl_timestamp[0] - jl_timestamp[1]) < (wj_timestamp[0] - wj_timestamp[1]))
			{
				//gettimeofday(&tv, NULL); // 获取当前时间
				//jl_timestamp[0] = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
				jl_timestamp[0]++;
				usleep(1000);
				if(cur_back_info.fileplback_flag[chandata->pback_flag] == 0)
					break;
			}
			printf("%lu,%lu,%lu,%lu,%lu,%lu\n",jl_timestamp[0],jl_timestamp[1],wj_timestamp[0],wj_timestamp[1],(jl_timestamp[0] - jl_timestamp[1]), (wj_timestamp[0] - wj_timestamp[1]));
			
			jl_timestamp[1] =  jl_timestamp[0];
			
		}
		else if(chandata->uiPbackMode == FULL_SPEED)//全速回放
		{
			sendfile_num += plback_data.length;
			if(sendfile_num >= SEND_FILE_FULL)/*全速情况发送文件不超过5M*/
			{
				//current_recd_info[chandata->recd_chan_num].fileplback_flag = 0;
			//	break;
			}

			//printf("0filename=%s\n",filename);
		}
		#endif
	//	printf("1filename=%s\n",filename);
       // ret = send(client_socket,&plback_data.recbuf,plback_data.length, 0);
       boad_status.uiPbackPkgSize[chandata->recd_chan_num] += sbuf.length;
#if 0
		ret =rio_dma_write(sriommpinfo[chandata->uiDstChan].sriofd, chandata->sPbackDspInfo.srioId, chandata->srioOffset,plback_data.recbuf, plback_data.length,  RIO_EXCHANGE_NWRITE, RIO_TRANSFER_SYNC, NULL);
		if (ret < 0) {
                printf("rio_dma_write send dma error\n");
               // close(flpback_info->socket_info);
                //return;
              //  break;
            }
       
		//printf("2filename=%s\n",filename);
		SendFrameCount++;
		if(chandata->uiPBackFrameCount > 0)
		{
			
			if(chandata->uiPBackFrameCount == SendFrameCount)
			{
				//current_recd_info[chandata->recd_chan_num].fileplback_flag = 0;
				break;
			}
		}
		
		dbinfo = SRIO_RECOD_PLAflag+chandata->uiDstChan+2;
	//	printf("chandata->uiDstChan=%d,dbinfo=%x,chandata->srioOffset=%x,chandata->sPbackDspInfo.srioId=%d,plback_data.length=%x\n",chandata->uiDstChan,dbinfo,chandata->srioOffset,chandata->sPbackDspInfo.srioId,plback_data.length);
		
	 	 do_dbsnd_test(sriommpinfo[chandata->uiDstChan].sriofd,chandata->sPbackDspInfo.srioId,dbinfo);
		//recvDoorbell(&chandata->uiDstChan);
		sem_wait(&SRIOpback_semid[chandata->uiDstChan]);
#endif

	
	//sbuf.endflag = 0x55aa;
	sbuf.ptraddr = (UINT64)ptr;
	
	

	
		msgctl(msgqid,IPC_STAT,&status);
		
		if(status.msg_qnum>50)
		{
			//printf("Messages in queue:%ld\n",status.msg_qnum);
			//printf("Bytes used:%lu\n",status.msg_cbytes);
		}
		while(status.msg_qnum > 0)
		{
			usleep(10);
			msgctl(msgqid,IPC_STAT,&status);
			if(cur_back_info.fileplback_flag[chandata->pback_flag]== 0)
				{
			printf("Messages in queue:%ld\n",status.msg_qnum);
			break;
				}
			//printf("Messages in queue:%ld\n",status.msg_qnum);
		}
		printf("--,rbuf.endflag=%x,%x,%x\n",sbuf.endflag,sbuf.ptraddr,ptr);
		////usleep(1000000);
		ptr=NULL;
		sbuf.timestamp = 0; 
		sbuf.endflag = 0xaa55;
			
		sbuf.mtype = 1;
		msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);
	
		time(&mtext.e_time);
		diff = mtext.e_time - mtext.s_time;
		fileoffset +=	 sbuf.length	;
		 if(diff > 1)
		 {
		 	time(&mtext.s_time);
	        //rate = 1024*1.0/diff;
	        //rate = rate*1024*1024*1000.0;
	        rate = fileoffset/diff;
			rate = rate/1024.0/1024.0;
	        printf("SRIOpback[%d] : %0.2f MB/s\n",rate,chandata->pback_flag);

			printf("Messages in queue:%ld\n",status.msg_qnum);
			printf("Bytes used:%lu\n",status.msg_cbytes);
			
			fileoffset=0;
		 }
	 }

	sbuf.endflag = 0x55aa;
	 sbuf.mtype = 1;
	msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);
	pthread_join(record_thread, NULL);

	SendFrameCount = 0;
	 if(cur_back_info.fileplback_flag[chandata->pback_flag]  != 0)
	{
		if(current_recd_info[chandata->recd_chan_num].fileplback_flag>0)
		current_recd_info[chandata->recd_chan_num].fileplback_flag--;
		cur_back_info.fileplback_flag[chandata->pback_flag] = 0;
	}
	else
	{

	}

	 if(sdmode == 0)
	 {
		if((current_recd_info[chandata->recd_chan_num].filesave_flag == 0)&&(current_recd_info[chandata->recd_chan_num].fileplback_flag == 0))//表示停止记录
		  {
				if(output_file[chandata->recd_chan_num] != NULL)
				{
				 // 关闭输出文件
			        fclose(output_file[chandata->recd_chan_num]);
			        output_file[chandata->recd_chan_num] = NULL;
				}
		  }
	 }
	else
	{
		 if(fp != NULL)
            {
                    // 打开输出文件
               fclose(fp);
				fp = NULL;
            }
		 if(filebuf != NULL)
		 {
			free(filebuf);
			filebuf = NULL;
		 }
		 if(fdtest != -1)
		 {
			close(fdtest);
			fdtest = -1;
		 }
	}
	  
	
	//close(client_socket);
	// close(server_socket);
	 free(arg);
	 printf("handle_pback_SRIO_sev over\n");
//	 Delete_File();
    pthread_exit(NULL);
	
}



