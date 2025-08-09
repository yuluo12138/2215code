#include "../global.h"

void *handle_recode_SRIO_sev(void *arg);

int do_ibwin_mmp(INBSRIOMMP_INFO *SRImmp)
{
	int ret;
	uint64_t ib_handle = SRImmp->loc_addr;
	

	ret = rio_ibwin_map(SRImmp->sriofd, &SRImmp->rio_base, SRImmp->ib_size, &ib_handle);
	if (ret) {
		printf("Failed to allocate/map IB buffer err=%d\n", ret);
		return ret;
	}
	SRImmp->loc_addr=ib_handle;;// MAP_SHARED|  MAP_ANONYMOUS|MAP_PRIVATE
	SRImmp->ibmap = mmap(NULL, SRImmp->ib_size, PROT_READ | PROT_WRITE,	MAP_SHARED,
		     SRImmp->sriofd, ib_handle);
	if (SRImmp->ibmap == MAP_FAILED) {
		perror("mmap");
		
	}
	printf("SRImmp->sriofd=%d,ib_handle=%x,SRImmp->ibmap=%d\n",SRImmp->sriofd,ib_handle,SRImmp->ibmap);
	memset(SRImmp->ibmap, 0, SRImmp->ib_size);

	printf("\tSuccessfully allocated/mapped IB buffer (rio_base=0x%x_%x)\n",
	       (uint32_t)(SRImmp->rio_base >> 32), (uint32_t)(SRImmp->rio_base & 0xffffffff));

	return 0;
}

int do_ibwin_unmmp1(INBSRIOMMP_INFO *SRImmp)
{
	int ret;
	uint64_t ib_handle = SRImmp->loc_addr;

	ret = rio_ibwin_free(SRImmp->sriofd, &ib_handle);
	if (ret)
		printf("Failed to release IB buffer err=%d\n", ret);


	return 0;
}

int do_ibwin_unmmp(INBSRIOMMP_INFO *SRImmp)
{
	int ret;
	uint64_t ib_handle = SRImmp->loc_addr;
	
	if (munmap(SRImmp->ibmap, SRImmp->ib_size))
		perror("munmap");

	ret = rio_ibwin_free(SRImmp->sriofd, &ib_handle);
	if (ret)
		printf("Failed to release IB buffer err=%d\n", ret);

	SRImmp->ibmap = NULL;
	return 0;
}


void *SRIO_record_thread(void * arg)
{
	//char chan_num = *(char *)arg;
	IP_INFO_s client_socket ;
	float rate;
	time_t diff;
	key_t key_thread;
	int msgqid_thread;
	struct msqid_ds status;
	struct RSIOmsgbuf rbuf;
	int recdnum = 0;
	time_diff mtext;
	memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));

	io_context_t ctx;
	struct iocb cb;
	struct iocb *cbs = &cb;
	struct io_event events[1];
	UINT64 file_len_num=0;

   char buf[NET_FRAME_MAX_LEN];

   memset(&ctx, 0, sizeof(ctx));
    if (io_setup(1, &ctx) < 0) {  // 初始化支持 1 个事件的 aio 上下文
        perror("io_setup 失败");
        exit(EXIT_FAILURE);
    }
	//nice(-19);

	// memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));
    key_thread = ftok(".", client_socket.chan_num+1);
    msgqid_thread = msgget(key_thread, IPC_CREAT | 0666);


	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(client_socket.chan_num+6, &mask); // 将CPU1添加到集合中

	//if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	//perror("pthread_setaffinity_np");
	//}
	rbuf.endflag = 0xaa55;
	rbuf.length = NET_FRAME_MAX_LEN;
	printf("SRIO_record_thread start key_thread= %d,chan_num=%d\n",key_thread,client_socket.chan_num);
    while ((!rcv_exit[0]))
    {
      msgrcv(msgqid_thread, &rbuf, sizeof( struct RSIOmsgbuf), 0, 0);
		recdnum++;

		
		//printf("chan_num=%d--recdnum=%d,rbuf.endflag=%x, rbuf.ptraddr=%x\n",client_socket.chan_num,recdnum,rbuf.endflag, rbuf.ptraddr);
		if(rbuf.endflag == 0x55aa)
		{
		printf("rbuf.endflag=%x\n",rbuf.endflag);
			break;
		}
		else if(rbuf.endflag == 0xaa55)
		{

		}
		else
		{
			printf("err  rbuf.endflag=%x,recdnum=%d\n",rbuf.endflag,recdnum);
		}
		if(rbuf.length != NET_FRAME_MAX_LEN)
		{
			printf("err  rbuf.save_data.length=%x,recdnum=%d\n",rbuf.length,recdnum);
		}

		if(file_fd[client_socket.chan_num] != -1)	
		{
			file_len_num+=NET_FRAME_MAX_LEN;
			ftruncate(file_fd[client_socket.chan_num],file_len_num);

			io_prep_pwrite(&cb, file_fd[client_socket.chan_num], (void *)rbuf.ptraddr, NET_FRAME_MAX_LEN, file_len_num-NET_FRAME_MAX_LEN);  // 准备异步写：从 map_addr 写入到 dest_fd 的偏移 0
			// 注意：map_addr 来自 mmap，已自然对齐；FILE_SIZE 是 BLOCK_SIZE 的倍数，确保 O_DIRECT 兼容
			if((((char*)rbuf.ptraddr)[0]!=0xea)||(((char*)rbuf.ptraddr)[1]!=0xea)||(((char*)rbuf.ptraddr)[2]!=0xea)||(((char*)rbuf.ptraddr)[3])!=0xea)
			printf("***recdnum=%x,sbuf.ptraddr=%x,head=0x%x%x%x%x,tail=0x%x%x%x%x\n",recdnum,rbuf.ptraddr,((char*)rbuf.ptraddr)[0],((char*)rbuf.ptraddr)[1],((char*)rbuf.ptraddr)[2],((char*)rbuf.ptraddr)[3],((char*)rbuf.ptraddr)[rbuf.length-4],((char*)rbuf.ptraddr)[rbuf.length-3],((char*)rbuf.ptraddr)[rbuf.length-2],((char*)rbuf.ptraddr)[rbuf.length-1]);

		    // 提交异步写入请求
		    if (io_submit(ctx, 1, &cbs) != 1) {
		        perror("io_submit fail");
		        io_destroy(ctx);
		      
		      break;
		    }
				// 第六步：等待异步操作完成
		    
		    if (io_getevents(ctx, 1, 1, events, NULL) != 1) {
		        perror("io_getevents 失败");
		    } else {
		        if (events[0].res < 0) {
		            fprintf(stderr, "aio_write fail: %ld\n", events[0].res);
		        } else {
		           // printf("write: %x\n", events[0].res);
					//perror("io_getevents write");
		        }
		    }
			
		}
		if(rbuf.ptraddr != 0)
		{	
			if (munmap((void*)rbuf.ptraddr, NET_FRAME_MAX_LEN))
				perror("munmap");
			
			rbuf.ptraddr = 0;
		}
    }
	io_destroy(ctx);
	printf("Net_record_thread  over rbuf.endflag=%x\n",rbuf.endflag);
}



void *handle_recode_SRIO_sev(void *arg)
{
	char chan_num = *(char *)arg;
	//SRIOFILE_RECD_INFO save_data;
	//struct Hmsgbuf sbuf;
	time_diff mtext;
	struct RSIOmsgbuf sbuf1,sbuf;
	UINT64		fnum_offset = 0;
	UINT64     timestamp = 0;
	UINT64     file_len_num=0;//文件长度计数
	UINT64     rectimestamp[255] = {0};//记录当前时间前100ms时间  100个环形数组
	UINT64	   recfnum_offset[255] = {0};
	UINT64	   recfnum_filelen[255] = {0};
	int rectimestamp_w = 0;//记录当前时间前100ms时间 存的数据位置
	int rectimestamp_r = 0;//记录当前时间前100ms时间 读的数据位置
	struct timeval tv;
	int ret;
	char filename[FILENAME_LENGTH];
	current_recd_info[chan_num].filesave_flag = 1;
	struct rio_event evt;

	pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性
	key_t key;
	key_t key1;
	int msgqid;
	int msgqid1;
	

	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	//CPU_SET(chan_num+3, &mask); // 将CPU1添加到集合中
	CPU_SET(chan_num+10, &mask); // 将CPU1添加到集合中
//	CPU_SET(chan_num+4, &mask); 
	//nice(-19);
	//char testbuf[4*1024*1024];
	char *ptr = NULL;
	char *ptr1 = NULL;

//	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
//	perror("pthread_setaffinity_np");
//	}
	file_fd[chan_num] = -1;
	struct msqid_ds status;
	key = ftok(".", chan_num+1);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	msgctl(msgqid,IPC_RMID,NULL);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	
	msgctl(msgqid,IPC_STAT,&status);
	while(status.msg_qnum>0)
	{
		msgrcv(msgqid, &sbuf, sizeof( struct RSIOmsgbuf), 0, 0);
		msgctl(msgqid,IPC_STAT,&status);
	}

	key1 = ftok(".", chan_num+50);
	msgqid1 = msgget(key1, 0666 | IPC_CREAT);
	msgctl(msgqid1,IPC_RMID,NULL);
	
	msgqid1 = msgget(key1, 0666 | IPC_CREAT);
	
	msgctl(msgqid1,IPC_STAT,&status);
	while(status.msg_qnum>0)
	{
		msgrcv(msgqid1, &sbuf, sizeof( struct RSIOmsgbuf), 0, 0);
		msgctl(msgqid1,IPC_STAT,&status);
	}

	
	sbuf.mtype = 1;
	sbuf.endflag = 0;
	printf("****key1=%d,key=%d\n",key1,key);
	sbuf1.mtype = 1;
	IP_INFO_s client_socket ;
	client_socket.chan_num = chan_num;




	
	
	 system(" sysctl -w kernel.msgmax=5242880");
	 system("sysctl -w kernel.msgmnb=2000000000");
	 pthread_t record_thread;//SRIO_record_thread Write_filetest
	 if (pthread_create(&record_thread, NULL, SRIO_record_thread/*SRIO_record_thread*/, &client_socket) != 0) {
		  perror("pthread_create");   
	  }
/*	if (pthread_create(&record_thread, NULL, Write_filetest, &chan_num) != 0) {
		  perror("pthread_create");   
	  }*/
/*
	int policy = SCHED_FIFO;
	int priority = 99;
	if(set_thread_priority(record_thread,policy,priority)!=0)
	{
		printf("Failed to set set_thread_priority\n");
	}
*/										
//	struct msqid_ds status;
	msgctl(msgqid,IPC_STAT,&status);

	status.msg_qbytes = 2000000000;//924288000;
	msgctl(msgqid,IPC_SET,&status);
	msgctl(msgqid,IPC_STAT,&status);
	printf("Messages in queue:%ld\n",status.msg_qnum);
	printf("Bytes used:%lu\n",status.msg_cbytes);
	printf("Max bytes allowed:%lu\n",status.msg_qbytes);
	printf("--pthread_create1 key=%d,chan_num=%d \n",key,chan_num);

	io_context_t ctx;
	struct iocb cb;
    struct iocb *cbs = &cb;
    struct io_event events[1];
	
	INBSRIOMMP_INFO SRImmp;
	SRImmp.rio_base = sriommpinfo[chan_num].rio_base;
	SRImmp.sriofd = sriommpinfo[chan_num].sriofd;
	SRImmp.ib_size = SRIO_FRAME_MAX_LEN;
	SRImmp.loc_addr = RIO_MAP_ANY_ADDR;
	SRImmp.ibmap=NULL;
	do_ibwin_mmp(&SRImmp);
	/******test*********/
	time_t diff;
	float rate;
	char testtflag=0;
	UINT64 fileoffset = 0;
	int  i =0;
	UINT16 dbinfo=0;
		/*************/
	printf("handle_recode_SRIO_sev  chan_num=%d,rio_base=%x,srioId=%x,ob_size=%x\n",chan_num,sriommpinfo[chan_num].rio_base,sriommpinfo[chan_num].srioId,sriommpinfo[chan_num].ob_size);

	while(sriommpinfo[chan_num].rec_flag)
	{
		
		sem_wait(&SRIOrec_semid[chan_num]);

		//printf("recodptr_writenum=%d,recodptr_readnum=%d\n",recodptr_writenum,recodptr_readnum);
		if(ptr==NULL)
			ptr =  mmap(NULL, NET_FRAME_MAX_LEN, PROT_READ | PROT_WRITE,  MAP_ANONYMOUS|MAP_PRIVATE, -1, 0);

	
		memcpy(ptr, SRImmp.ibmap,NET_FRAME_MAX_LEN);
		//memcpy(ptr, SRImmp.ibmap,NET_FRAME_MAX_LEN);
		sbuf1.ptraddr =  (UINT64)ptr;//SRImmp.ibmap;
		if(SRImmp.ibmap[0]!= 0xea)
		printf("SRImmp.ibmap=%x,%x,%x,%x\n",SRImmp.ibmap[0],SRImmp.ibmap[1],SRImmp.ibmap[NET_FRAME_MAX_LEN-4],SRImmp.ibmap[NET_FRAME_MAX_LEN-3]);

		if(replay_flag[chan_num] == 0xaa)
		{

			if(ptr1==NULL)
			ptr1 =  mmap(NULL, NET_FRAME_MAX_LEN, PROT_READ | PROT_WRITE,  MAP_ANONYMOUS|MAP_PRIVATE, -1, 0);
			memcpy(ptr1, SRImmp.ibmap,NET_FRAME_MAX_LEN);
			
			sbuf.ptraddr =  (UINT64)ptr1;
			sbuf.length = sriommpinfo[chan_num].ob_size;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0xaa55;

			sbuf.mtype = 1;
			msgctl(msgqid1,IPC_STAT,&status);
		
			while(status.msg_qnum>200)//(NETPLMAX-1)
			{
				usleep(100);
				msgctl(msgqid1,IPC_STAT,&status);
				if(replay_flag[chan_num] == 0xaa)
				{
					continue;
				}
				else
				{
					break;
				}
				if(sriommpinfo[chan_num].rec_flag==0)
					break;
			}
			msgsnd(msgqid1, &sbuf, sizeof(struct RSIOmsgbuf), 0);
			ptr1=NULL;
			
		}
		else if(replay_flag[chan_num] == 0xbb)
		{
		printf("******replay_flag[chan_num]=%x****\n",replay_flag[chan_num]);
			replay_flag[chan_num] =0x55;

			sbuf.ptraddr =  0;
			sbuf.length = sriommpinfo[chan_num].ob_size;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0x55aa;

			sbuf.mtype = 1;
			msgctl(msgqid1,IPC_STAT,&status);
			printf("******replay_flag[chan_num]=%x****status.msg_qnum=%d\n",replay_flag[chan_num],status.msg_qnum);
		/*	while(status.msg_qnum>200)//(NETPLMAX-1)
			{
				usleep(100);
				msgctl(msgqid1,IPC_STAT,&status);
			}*/
			msgsnd(msgqid1, &sbuf, sizeof(struct RSIOmsgbuf), 0);
		}
		else
		{
			usleep(500);
		}
	
		ptr = NULL;

		//printf("recv   SRIOrec_semid[%d]\n",chan_num);
		if(sriommpinfo[chan_num].rec_flag == 0)
			break;
		/******test******/
		 if(testtflag == 0)
		 {
		 	time(&mtext.s_time);
			printf("rsriotest ---sbuf.mtext.s_time =%d\n",mtext.s_time);
			testtflag = 1;
		 }
		
		 
		gettimeofday(&tv, NULL); // 获取当前时间
        timestamp = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
       

		sbuf1.length = sriommpinfo[chan_num].ob_size;
		sbuf1.timestamp = timestamp;
		sbuf1.endflag = 0xaa55;
		
		 if(file_fd[chan_num] == -1)
        {
                // 打开输出文件
			memset(filename,0,FILENAME_LENGTH);

			sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,chaninfo[chan_num].recd_chan_num, /*chaninfo[chan_num].uiSrioID*/0,0/*timestamp*/);

			pthread_mutex_lock(&file_mutex[chan_num]);


			file_fd[chan_num]=open(filename,O_RDWR | O_CREAT |O_TRUNC|O_DIRECT ,0644);//O_DIRECT  O_DIRECT |O_DIRECT
			/* memset(&ctx, 0, sizeof(ctx));
			if (io_setup(1, &ctx) < 0) {  // 初始化支持 1 个事件的 aio 上下文
			    perror("io_setup 失败");
			    close(file_fd[chan_num]);
			 
			    exit(EXIT_FAILURE);
			}*/
			printf("filename=%s,file_fd[chan_num]=%d\n",filename,file_fd[chan_num]);


			pthread_mutex_unlock(&file_mutex[chan_num]);
            current_recd_info[chan_num].timestamp = timestamp;
            current_recd_info[chan_num].times100tamp =  current_recd_info[chan_num].timestamp;
            current_recd_info[chan_num].num_offset = 0;
            memcpy(current_recd_info[chan_num].filename,filename,FILENAME_LENGTH);
            current_recd_info[chan_num].filesave_flag = 1;  //当前是否正在记录 1 正在记录 0 停止记录
            current_recd_info[chan_num].recd_num = chan_num; //当前记录的通道号 0-10 网口1-11  11-40 SRIO0 -29
			current_recd_info[chan_num].sum_num_offset = 0;
			current_recd_info[chan_num].local_frame = 0;
			rectimestamp_w = 0;
			rectimestamp_r = 0;
			rectimestamp[rectimestamp_w] = timestamp;
			recfnum_filelen[rectimestamp_w] = 0;
            fnum_offset = 0;
			FileName_read_write(0,1,current_recd_info[chan_num].filename,chan_num);
        }
        else
        {
            fnum_offset++;
			if(timestamp - rectimestamp[rectimestamp_w] >= 1)
			{
				rectimestamp_w++;
				if(rectimestamp_w >= 255)
					rectimestamp_w = 0;
				//if(rectimestamp_w != rectimestamp_r)
				rectimestamp[rectimestamp_w] = timestamp;
				recfnum_offset[rectimestamp_w] = fnum_offset;
				recfnum_filelen[rectimestamp_w] = file_len_num;
			}
            if((timestamp - current_recd_info[chan_num].timestamp )>= 100)//将当前时间的前100ms时间戳 存入current_recd_info[chan_num].times100tamp
            {
            	while((timestamp - rectimestamp[rectimestamp_r] )>100)
           		{
           			current_recd_info[chan_num].num_offset = recfnum_offset[rectimestamp_r];
	                current_recd_info[chan_num].times100tamp =  rectimestamp[rectimestamp_r];//current_recd_info[chan_num].timestamp;
	             
					current_recd_info[chan_num].timestamp = timestamp;//rectimestamp[rectimestamp_r];
					current_recd_info[chan_num].local_frame = recfnum_filelen[rectimestamp_r];
					//printf("rectimestamp_r=%d\n",rectimestamp_r);
					rectimestamp_r++;
				   if(rectimestamp_r >= 255)
						rectimestamp_r = 0;
				}  
            }
			current_recd_info[chan_num].sum_num_offset = fnum_offset;//当前存储的总帧数

        }
       	file_len_num += (sriommpinfo[chan_num].ob_size);//+3*sizeof(UINT64)
		fileoffset  += (sriommpinfo[chan_num].ob_size+3*sizeof(UINT64));
		boad_status.uiRecdPkgSize[chan_num] = file_len_num;

		
			
	

		
		sbuf1.mtype = 1;
		msgctl(msgqid,IPC_STAT,&status);
	
		while(status.msg_qnum>1000)//(NETPLMAX-1)
		{
			usleep(100);
			msgctl(msgqid,IPC_STAT,&status);
			if(sriommpinfo[chan_num].rec_flag==0)
					break;
		}
		msgsnd(msgqid, &sbuf1, sizeof(struct RSIOmsgbuf), 0);

	
		//do_dbsnd_test(sriommpinfo[chan_num].sriofd,sriommpinfo[chan_num].srioId/*chaninfo[chan_num].uiSrioID*/,payload[chan_num] /*ret*/);
		DBsnd_test(sriommpinfo[chan_num].sriofd,sriommpinfo[chan_num].srioId/*chaninfo[chan_num].uiSrioID*/,payload[chan_num] ,chan_num/*ret*/);

	
		time(&mtext.e_time);
		diff = mtext.e_time - mtext.s_time;
				//printf("test ---sbuf.mtext.s_time =%d,%d,diff=%d\n",sbuf.mtext.s_time,sbuf.mtext.e_time,diff);
		 if(diff > 1)
		 {
		 	time(&mtext.s_time);
	        //rate = 1024*1.0/diff;
	        //rate = rate*1024*1024*1000.0;
	        rate = fileoffset/diff;
			rate = rate/1024.0/1024.0;
	        printf("RECODE[%d] : %0.2f MB/s,status.msg_qnum=%d,replay_flag=%x\n",rate,chan_num,status.msg_qnum,replay_flag[chan_num]);
			fileoffset=0;
		 }
		
			
	}
	sbuf1.length = sriommpinfo[chan_num].ob_size;
	sbuf1.timestamp = timestamp;
	sbuf1.endflag = 0x55aa;
	sbuf1.mtype = 1;
	
	msgsnd(msgqid, &sbuf1, sizeof(struct RSIOmsgbuf), 0);
	// pthread_mutex_unlock(&file_mutex[chan_num]);

	if(replay_flag[chan_num] == 0xaa)
	{
		replay_flag[chan_num] =0x55;
		sbuf.ptraddr =  0;
		sbuf.length = sriommpinfo[chan_num].ob_size;
		sbuf.timestamp = timestamp;
		sbuf.endflag = 0x55aa;
		sbuf.mtype = 1;
		msgsnd(msgqid1, &sbuf, sizeof(struct RSIOmsgbuf), 0);
	}

	 pthread_join(record_thread, NULL);

	if(file_fd[chan_num] != -1)
	{
	printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
		if(current_recd_info[chan_num].fileplback_flag == 0)//文件正在回放不关闭文件
		{
			// 关闭输出文件
			close(file_fd[chan_num]);
			file_fd[chan_num] = -1;
		}
		current_recd_info[chan_num].filesave_flag = 0; 
		fnum_offset = 0;
		rectimestamp_w = 0;
		rectimestamp_r = 1;
	}


	// io_destroy(ctx);  // 销毁 aio 上下文

	do_ibwin_unmmp(&SRImmp);

	chaninfo[chan_num].rec_flag = 0;
	sriommpinfo[chan_num].rec_flag = 0;
	free(arg);
	printf("handle_recode_srio_sev over\n");
    pthread_exit(NULL);
}
