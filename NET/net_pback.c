#include "../global.h"

void *handle_40G_netcmd_pback(void *arg);


void *NET40G_net_pback_send(void *arg)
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
	struct NRmsgbuf sbuf;
	struct timespec start,end;
	UINT64 timediff= 0;
	 key = ftok(".", chandata->pback_flag+50);
	msgqid = msgget(key, 0666 | IPC_CREAT);

	  cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chandata->pback_flag+2, &mask); // 将CPU1添加到集合中

	//if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	//perror("pthread_setaffinity_np");
	//}
	unsigned long long sNum;
		printf("--pthread_create1 key=%d,chan_num=%d,uiDstChan=%d \n",key,chandata->recd_chan_num,chandata->uiDstChan);
	while((!rcv_exit[0]))
	{
		ret = msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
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
			//continue;
			break;
		}
		if(sbuf.length != NET_FRAME_MAX_LEN)
		{
			printf("err  rbuf.save_data.length=%x,recdnum=%d\n",sbuf.length,recdnum);
		}
		
		if(cur_back_info.fileplback_flag[chandata->pback_flag])//表示正在记录
		{
			clock_gettime(CLOCK_MONOTONIC, &start);
			//printf("0,fileplback_flag=%d,socket_info=%d,ptraddr=%x\n",cur_back_info.fileplback_flag[chandata->pback_flag],chandata->ipinfo[chandata->pback_flag]->socket_info,(char*)sbuf.ptraddr);fflush(stdout);
			
			
		//	printf("1,fileplback_flag=%d,socket_info=%d,ptraddr=%x\n",cur_back_info.fileplback_flag[chandata->pback_flag],chandata->ipinfo[chandata->pback_flag]->socket_info,(char*)sbuf.ptraddr);fflush(stdout);
			 ret = send(chandata->ipinfo[chandata->pback_flag]->socket_info,(char*)sbuf.ptraddr,sbuf.length,MSG_NOSIGNAL );//MSG_DONTWAIT MSG_NOSIGNAL
		//	 sNum = (((char*)sbuf.ptraddr)[9]<<16)+(((char*)sbuf.ptraddr)[8]<<24)+(((char*)sbuf.ptraddr)[6]<<8)+((char*)sbuf.ptraddr)[7];
		//	printf("sNum=%x,sbuf.ptraddr=%x,ret=%x,head=%x,%x,tail=%x,%x\n",sNum,sbuf.ptraddr,ret,((char*)sbuf.ptraddr)[0],((char*)sbuf.ptraddr)[1],((char*)sbuf.ptraddr)[sbuf.length-2],((char*)sbuf.ptraddr)[sbuf.length-1]);
		//	printf("2,fileplback_flag=%d,socket_info=%d,ptraddr=%x\n",cur_back_info.fileplback_flag[chandata->pback_flag],chandata->ipinfo[chandata->pback_flag]->socket_info,(char*)sbuf.ptraddr);fflush(stdout);
			
		if (ret <= 0) {
            if (errno == EPIPE || errno == ECONNRESET) {
                printf("handle_pback_tcp_sev Client  disconnected\n");
               // close(flpback_info->socket_info);
               // return;
              
             // break;
             cur_back_info.fileplback_flag[chandata->pback_flag]=0;
            }
			else {
                perror("handle_pback_tcp_sev send  error");
               // close(flpback_info->socket_info);
                //return;
              //  break;
              cur_back_info.fileplback_flag[chandata->pback_flag]=0;
            }
       	 }
			clock_gettime(CLOCK_MONOTONIC, &end);
			timediff = end.tv_nsec - start.tv_nsec;
			
			// printf("NET send timediff=%dns,%ds\n",timediff,end.tv_sec - start.tv_sec);
		}
		if(sbuf.ptraddr != 0)
		free((char*)sbuf.ptraddr);
		sbuf.ptraddr = 0;
		sbuf.endflag = 0;
	}
	printf("NET40G_net_pback_send over  pback_flag=%d\n",chandata->pback_flag);
		
}


void *handle_40G_net_pback_client(void *arg)
{
	
	NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;//通过回放信息 解析出回放通道
	   
	//	NETFILE_RECD_INFO plback_data;
		FILE *fp = NULL;
	int  fdtest=-1;
		UINT64 offsetnum = 0;//current_recd_info[chandata->recd_chan_num].num_offset;
		UINT32			SendFrameCount = 0;//记录发送多少帧数据 
		UINT64	   jl_timestamp[2]= {0,0};
		UINT64	   wj_timestamp[2]= {0,0};
		char filename[FILENAME_LENGTH];
		UINT64	   sendfile_num = 0;//记录发送总的文件长度
		int ret = 0;
		UINT64	  flocal_frame = 0;//当前帧在文件中的位置
	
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
		 char * ptr= NULL;
		/* send_cmd.uiHead = HEAD;
		 send_cmd.uiEnd = TAIL;
		 send_cmd.uiLen = sizeof(RM_CMD_REQ_S);
	   
		 send_cmd.uiCmdID = RM_FLPBACK;*///RM_MODULESTATUS;/*心跳*/


		key_t key;
		int msgqid;
		pthread_t record_thread;
		struct NRmsgbuf sbuf;
		struct msqid_ds status;
	

		 
		pthread_attr_t b; //线程属性
		pthread_attr_init(&b);	//初始化线程属性
		pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	   //设置线程属性

		char sdmode = 0; //实时发送 还是发送最近的一个文件  根据当前是否在记录确定 0  实时发送 1 发送最近存的文件
	printf("accept ok filesave_flag = %d,chandata->recd_chan_num=%d\n",current_recd_info[chandata->recd_chan_num].filesave_flag,chandata->recd_chan_num);
	if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
	{
		sdmode = 0;
		flocal_frame = current_recd_info[chandata->recd_chan_num].local_frame;
		offsetnum = current_recd_info[chandata->recd_chan_num].num_offset;

	printf("offsetnum=%d,sum_num_offset=%d\n",offsetnum,current_recd_info[chandata->recd_chan_num].sum_num_offset);
	
	}
	else
	{
		sdmode = 1;
		memset(filename,0,FILENAME_LENGTH);
		FileName_read_write(1,0,filename,chandata->recd_chan_num);	

		
		
		key = ftok(".", chandata->pback_flag+50);
		msgqid = msgget(key, 0666 | IPC_CREAT);
		msgctl(msgqid,IPC_RMID,NULL);
		
		msgqid = msgget(key, 0666 | IPC_CREAT);
		sbuf.mtype = 1;
		sbuf.endflag = 0;
		if (pthread_create(&record_thread, NULL, NET40G_net_pback_send, arg) != 0) {
			  perror("pthread_create");   
		  }
		msgctl(msgqid,IPC_STAT,&status);

		status.msg_qbytes = 2000000000;//924288000;
		msgctl(msgqid,IPC_SET,&status);
		msgctl(msgqid,IPC_STAT,&status);
		printf("--pthread_create1 key=%d,chan_num=%d \n",key,chandata->recd_chan_num);

		//printf("filename=%s,chan_num=%d\n",filename,chandata->recd_chan_num);
	}

	int revbuf_size = NET_FRAME_MAX_LEN*4;
	int revbuf_size1 = 0;
	socklen_t len = sizeof(revbuf_size1);
	 setsockopt(chandata->ipinfo[chandata->pback_flag]->socket_info, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(chandata->ipinfo[chandata->pback_flag]->socket_info, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));

	if(getsockopt(chandata->ipinfo[chandata->pback_flag]->socket_info, SOL_SOCKET, SO_SNDBUF, &revbuf_size1,&len )<0)
		perror("getsockopt********failed\n");

	 int flag = 1;

	 
	setsockopt(chandata->ipinfo[chandata->pback_flag]->socket_info, IPPROTO_TCP, TCP_NODELAY, &flag , sizeof(flag ));
	setsockopt(chandata->ipinfo[chandata->pback_flag]->socket_info, IPPROTO_TCP, TCP_QUICKACK, &flag , sizeof(flag ));
	printf("*socket_info=%d**revbuf_size1=%x,offsetnum=%lu,%lu,%d,flocal_frame=%lu,%d,filename=%s\n",chandata->ipinfo[chandata->pback_flag]->socket_info,revbuf_size1,offsetnum,current_recd_info[chandata->recd_chan_num].sum_num_offset,current_recd_info[chandata->recd_chan_num].filesave_flag,flocal_frame,cur_back_info.fileplback_flag[chandata->pback_flag] ,filename);
/*
cpu_set_t mask;
CPU_ZERO(&mask); // 清空CPU集合
CPU_SET(chandata->recd_chan_num+5, &mask); // 将CPU1添加到集合中

if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
perror("pthread_setaffinity_np");
}

*/
	 while(cur_back_info.fileplback_flag[chandata->pback_flag])
	 {
		 
		if(sdmode == 0)
		{
			
			
		}
		else //表示停止记录
		{

		// pthread_mutex_lock(&file_mutex[chandata->recd_chan_num]);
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
			// fseek(fp, ((offsetnum)*sizeof(NETFILE_RECD_INFO)), SEEK_SET); 
			/* if(fread((void *)&sbuf.timestamp, 3*sizeof(UINT64), 1, fp) != 1)
	        {
	            printf("open fread failed\n");
				  break;
	            
	        }*/
		//	 printf("0 timestamp=%lu,length=%d,endflag=%d\n",sbuf.timestamp,sbuf.length,sbuf.endflag);
			/* if(sbuf.endflag == 0x55aa)
			 {
			 	free(ptr);
				break;
			 }
			*/
			 fseek(fp, ((offsetnum)*NET_FRAME_MAX_LEN), SEEK_SET); 
	        if(fread((void *)ptr, NET_FRAME_MAX_LEN, 1, fp) != 1)
	        {
	            printf("open fread failed\n");
				  break;
	            
	        }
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
			ptr=malloc(NET_FRAME_MAX_LEN);
			// lseek(fdtest,(((offsetnum)*NET_FRAME_MAX_LEN)), SEEK_SET);
			 offsetnum++;
			  sbuf.length = NET_FRAME_MAX_LEN;
			// printf("0 timestamp=%lu,length=%d\n",plback_data.timestamp,plback_data.length);
	        if(read(fdtest,(void *)ptr, sbuf.length) <= 0)
	        {
	            printf("open read failed\n");
				  break;
	            
	        }
			#endif
			offsetnum++;

			
			sbuf.ptraddr = (UINT64)ptr;
			msgctl(msgqid,IPC_STAT,&status);
			
			if(status.msg_qnum>5)
			{
				//printf("Messages in queue:%ld\n",status.msg_qnum);
				//printf("Bytes used:%lu\n",status.msg_cbytes);
			}
		//	printf("offsetnum=%d,%d,Messages in queue:%ld\n",offsetnum,current_recd_info[chandata->recd_chan_num].sum_num_offset,status.msg_qnum);
			while(status.msg_qnum > 1)
			{
				usleep(1);
				msgctl(msgqid,IPC_STAT,&status);
				if(cur_back_info.fileplback_flag[chandata->pback_flag] == 0)
					{
				printf("Messages in queue:%ld\n",status.msg_qnum);
				break;
					}
			}
			//printf("--,rbuf.endflag=%x,%x,%x\n",sbuf.endflag,sbuf.ptraddr,ptr);
			////usleep(1000000);
		//	printf("%x,%x,%x,%x,ptr=%d\n",ptr[0],ptr[1],ptr[NET_FRAME_MAX_LEN-2],ptr[NET_FRAME_MAX_LEN-1],ptr);
		//	sleep(1);
			ptr=NULL;
		    sbuf.timestamp = 0; 
			sbuf.endflag = 0xaa55;
			sbuf.length = NET_FRAME_MAX_LEN;
			sbuf.mtype = 1;
			
			msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);
			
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
		//	printf("%lu,%lu,%lu,%lu,%lu,%lu\n",jl_timestamp[0],jl_timestamp[1],wj_timestamp[0],wj_timestamp[1],(jl_timestamp[0] - jl_timestamp[1]), (wj_timestamp[0] - wj_timestamp[1]));
			while((jl_timestamp[0] - jl_timestamp[1]) < (wj_timestamp[0] - wj_timestamp[1]))
			{
				//gettimeofday(&tv, NULL); // 获取当前时间
				//jl_timestamp[0] = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
				jl_timestamp[0]++;
				usleep(1000);
				if(cur_back_info.fileplback_flag[chandata->pback_flag] == 0)
					break;
			}
		//	printf("%lu,%lu,%lu,%lu,%lu,%lu\n",jl_timestamp[0],jl_timestamp[1],wj_timestamp[0],wj_timestamp[1],(jl_timestamp[0] - jl_timestamp[1]), (wj_timestamp[0] - wj_timestamp[1]));
			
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
	//	printf("1filename=%s\n",filename);
#endif
		boad_status.uiPbackPkgSize[chandata->recd_chan_num] += sbuf.length;
		//char flag = 1;



	
		
	//	for(int i = 0;i<2; i++)
      //  ret = send(chandata->ipinfo->socket_info,&PPlback_data[i].recbuf,PPlback_data[i].length, 0);
   /* sigframelen = 0;
      while(sigframelen < plback_data.length)
      	{
		 ret = send(chandata->ipinfo->socket_info,&plback_data.recbuf[sigframelen],plback_data.length-sigframelen,0 );//MSG_DONTWAIT
        if (ret < 0) {
            if (errno == EPIPE || errno == ECONNRESET) {
                printf("handle_pback_tcp_sev Client  disconnected\n");
               // close(flpback_info->socket_info);
               // return;
               sigframelen = plback_data.length;
              break;
            }
			else if (errno == EAGAIN || errno == EWOULDBLOCK)
			{
			//	usleep(1000);
				continue;
			}
			else {
                perror("handle_pback_tcp_sev send  error");
               // close(flpback_info->socket_info);
                //return;
                break;
            }
       	 }
		sigframelen+= ret;
      	}*/
		//printf("2filename=%s\n",filename);
		
		fileoffset  += sbuf.length;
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
	        printf("net pback[%d] : %0.2f MB/s\n",rate,chandata->pback_flag);
			printf("Messages in queue:%ld\n",status.msg_qnum);
			fileoffset=0;
		 }
		
		 SendFrameCount++;
		if(chandata->uiPBackFrameCount > 0)
		{
			
			if(chandata->uiPBackFrameCount == SendFrameCount)
			{
				//current_recd_info[chandata->recd_chan_num].fileplback_flag = 0;
				//current_recd_info[chandata->recd_chan_num].fileplback_flag--;
			//	break;
			}
		}
	 }
	 	
	sbuf.endflag = 0x55aa;
	 sbuf.mtype = 1;
	 sbuf.ptraddr = 0;
	msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

	printf("0chandata->pback_flag=%d,cur_back_info.fileplback_flag[chandata->pback_flag]=%d\n",chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag]);
	
	if(sdmode == 1)
	pthread_join(record_thread, NULL);
	SendFrameCount = 0;
	 
	if(cur_back_info.fileplback_flag[chandata->pback_flag]  != 0)
	{
		if(current_recd_info[chandata->recd_chan_num].fileplback_flag>0)
		current_recd_info[chandata->recd_chan_num].fileplback_flag--;
		cur_back_info.fileplback_flag[chandata->pback_flag] = 0;
		printf("1chandata->pback_flag=%d,cur_back_info.fileplback_flag[chandata->pback_flag]=%d\n",chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag]);
	}
	else
	{

	}

	 if(sdmode == 0)
	 {
		if((current_recd_info[chandata->recd_chan_num].filesave_flag == 0)&&(current_recd_info[chandata->recd_chan_num].fileplback_flag == 0))//表示停止记录
		  {
		  	 #ifdef  FILE_FFWR
				if(output_file[chandata->recd_chan_num] != NULL)
				{
				 // 关闭输出文件
			        fclose(output_file[chandata->recd_chan_num]);
			        output_file[chandata->recd_chan_num] = NULL;
				}
				#else
				if(file_fd[chandata->recd_chan_num] != -1)
				{
				 // 关闭输出文件
			        close(file_fd[chandata->recd_chan_num]);
			        file_fd[chandata->recd_chan_num] = -1;
				}
				#endif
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
		 printf("handle_pback_tcp_sev free(filebuf) start\n");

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
		  printf("handle_40G_net_pback_client free(filebuf) end\n");
	}
	
	close(chandata->ipinfo[chandata->pback_flag]->socket_info);
//	 close(server_socket);
	 free(chandata->ipinfo[chandata->pback_flag]);
	 printf("handle_40G_net_pback_client over  chandata->pback_flag=%d\n",chandata->pback_flag);
    pthread_exit(NULL);		
}


void *handle_40G_netcmd_pback1(void *arg)
{
	 NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;//通过回放信息 解析出回放通道
   
  	NETFILE_RECD_INFO plback_data;
    FILE *fp = NULL;
	UINT64 offsetnum = 0;//current_recd_info[chandata->recd_chan_num].num_offset;
	UINT32			SendFrameCount = 0;//记录发送多少帧数据 
	UINT64     jl_timestamp[2]= {0,0};
	UINT64     wj_timestamp[2]= {0,0};
	char filename[FILENAME_LENGTH];
	UINT64     sendfile_num = 0;//记录发送总的文件长度
	int ret = 0;
	UINT64    flocal_frame = 0;//当前帧在文件中的位置

	UINT64 filebuf_loc=0; //记录filebuf当前读取的位置
	char  *filebuf= NULL;
	struct stat f_stat;
	struct timeval tv;
	/* send_cmd.uiHead = HEAD;
     send_cmd.uiEnd = TAIL;
     send_cmd.uiLen = sizeof(RM_CMD_REQ_S);
   
     send_cmd.uiCmdID = RM_FLPBACK;*///RM_MODULESTATUS;/*心跳*/

	 
    pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);      //设置线程属性

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        pthread_exit(NULL);
    }
	
    // 设置 SO_REUSEADDR 选项
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR|SO_REUSEPORT, &opt, sizeof(opt));

	int revbuf_size = 4*NET_FRAME_MAX_LEN;
		socklen_t len = sizeof(revbuf_size);
	 setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));

    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(chandata->netSrcInfo.port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("pback-bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }
	 int client_num=0;
	 int client_max=0;
	  if(chandata->recd_chan_num == 3)
	  	{
			client_max = 2;
	  }
	  else
	  	client_max =1 ;
	   pthread_t client_thread[5];
	 printf("****filesave_fla=%d handle_pback_tcp_sev Listening  (IP: %x) port %d,recd_chan_num=%d,client_max=%5d\n",current_recd_info[chandata->recd_chan_num].filesave_flag, chaninfo[chandata->recd_chan_num].ipaddr, chandata->netSrcInfo.port,chandata->recd_chan_num,client_max);
	 while ((!rcv_exit[0])) {

	 struct sockaddr_in client_addr;
	 socklen_t client_len = sizeof(client_addr);
    int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
	 setsockopt(client_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(client_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
    if (client_socket < 0) {
        perror("accept");
      //  continue;
      current_recd_info[chandata->recd_chan_num].fileplback_flag = 0;
    }


	
		if(client_max == 2)
		{
			if(client_num == 0)
				{
				//chandata->recd_chan_num = 3;
				current_recd_info[chandata->recd_chan_num].fileplback_flag ++;  //当前是否正在回放 1 正在回放 0 停止回放 

				
				}
										
			else if(client_num == 1)
				{
				chandata->recd_chan_num = 8;
				
				current_recd_info[chandata->recd_chan_num].fileplback_flag ++;
			
				
				chandata->pback_flag = chandata->recd_chan_num;
				cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
				cur_back_info.ipaddr[chandata->pback_flag] =  server_addr.sin_addr.s_addr;
				//cur_back_info.port[chandata->pback_flag] =  cur_back_info.port[0];//client_addr.sin_port;
				cur_back_info.mode[chandata->pback_flag] = 1;

				boad_status.uiPbackPkgSize[ chandata->recd_chan_num] = 0;
				}
			else if(client_num == 2)
				{
				chandata->recd_chan_num = 9;
				current_recd_info[chandata->recd_chan_num].fileplback_flag ++;
			
				
				chandata->pback_flag = chandata->recd_chan_num;
				cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
				cur_back_info.ipaddr[chandata->pback_flag] =  server_addr.sin_addr.s_addr;
				cur_back_info.port[chandata->pback_flag] =  client_addr.sin_port;
				cur_back_info.mode[chandata->pback_flag] = 1;

				boad_status.uiPbackPkgSize[ chandata->recd_chan_num] = 0;
				}
				else if(client_num == 3)
					{
				chandata->recd_chan_num = 10;
				current_recd_info[chandata->recd_chan_num].fileplback_flag ++;
			
				
				chandata->pback_flag = chandata->recd_chan_num;
				cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
				cur_back_info.ipaddr[chandata->pback_flag] =  server_addr.sin_addr.s_addr;
				cur_back_info.port[chandata->pback_flag] =  client_addr.sin_port;
				cur_back_info.mode[chandata->pback_flag] = 1;

				boad_status.uiPbackPkgSize[ chandata->recd_chan_num] = 0;
				}
			}

		if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
		{
			sendsocket_info[chandata->pback_flag] =client_socket;
			
			cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
			cur_back_info.rechan[chandata->pback_flag] = chandata->recd_chan_num;
			printf("client_num=%d,chandata->recd_chan_num=%d,chandata->pback_flag=%d,fileplback_flag=%d\n",client_num,chandata->recd_chan_num,chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag]);
			client_num++;
			if(client_num >= client_max)
						break;
		}
		else
		{
			// 创建线程处理客户端
	        chandata->ipinfo[chandata->pback_flag] = malloc(sizeof(IP_INFO_s));
	       // int *client_fd = malloc(sizeof(int));
	       // *client_fd = client_socket;
	        chandata->ipinfo[chandata->pback_flag]->socket_info = client_socket;
	        
	        chandata->ipinfo[chandata->pback_flag]->ipaddr = server_addr.sin_addr.s_addr;
	        chandata->ipinfo[chandata->pback_flag]->port = client_addr.sin_port;
			chandata->ipinfo[chandata->pback_flag]->chan_num = chandata->recd_chan_num;
			cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
			cur_back_info.rechan[chandata->pback_flag] = chandata->recd_chan_num;
			
			client_num++;
			printf("client_num=%d,chandata->recd_chan_num=%d,chandata->pback_flag=%d,fileplback_flag=%d\n",client_num,chandata->recd_chan_num,chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag] );
	       // printf("ipinfo->socket_info=%d,ipinfo->port=%x,ipinfo->ipaddr=%x,client_socket=%d,client_num=%d\n",ipinfo->socket_info,ipinfo->port,ipinfo->ipaddr,client_socket,client_num);
	       //&b
	        if (pthread_create(&client_thread[client_num], NULL, handle_40G_net_pback_client, chandata) != 0) {
	            perror("pthread_create");
	            close(client_socket);
	        }
			if(client_num >= client_max)
						break;

	 	}
	 }
	sleep(1);
	 
	if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
	{
		while(cur_back_info.fileplback_flag[chandata->pback_flag])
		{
			usleep(100000);
			//printf("fileplback_flag=%d,chandata->pback_flag=%d\n",cur_back_info.fileplback_flag[chandata->pback_flag],chandata->pback_flag);
		}
		printf("->fileplback_flag[0]=%d,fileplback_flag=%d,chandata->pback_flag=%d\n",cur_back_info.fileplback_flag[0],cur_back_info.fileplback_flag[chandata->pback_flag],chandata->pback_flag);
	}
	else
	{
	 for(int i = 0; i < client_num; i++)
	 	pthread_join(client_thread[i+1], NULL);
	}
	free(arg);
    close(server_socket);
	
}




void *handle_40G_netcmd_pback(void *arg)
{
	 NETSRIOTH_PBACK *chandata = (NETSRIOTH_PBACK *)arg;//通过回放信息 解析出回放通道
   
  	NETFILE_RECD_INFO plback_data;
    FILE *fp = NULL;
	UINT64 offsetnum = 0;//current_recd_info[chandata->recd_chan_num].num_offset;
	UINT32			SendFrameCount = 0;//记录发送多少帧数据 
	UINT64     jl_timestamp[2]= {0,0};
	UINT64     wj_timestamp[2]= {0,0};
	char filename[FILENAME_LENGTH];
	UINT64     sendfile_num = 0;//记录发送总的文件长度
	int ret = 0;
	UINT64    flocal_frame = 0;//当前帧在文件中的位置

	UINT64 filebuf_loc=0; //记录filebuf当前读取的位置
	char  *filebuf= NULL;
	struct stat f_stat;
	struct timeval tv;
	int client_num=0;
	 int client_max=0;
	/* send_cmd.uiHead = HEAD;
     send_cmd.uiEnd = TAIL;
     send_cmd.uiLen = sizeof(RM_CMD_REQ_S);
   
     send_cmd.uiCmdID = RM_FLPBACK;*///RM_MODULESTATUS;/*心跳*/

	 
    pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);      //设置线程属性

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        pthread_exit(NULL);
    }
	
    // 设置 SO_REUSEADDR 选项
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR|SO_REUSEPORT, &opt, sizeof(opt));

	int revbuf_size = 4*NET_FRAME_MAX_LEN;
		socklen_t len = sizeof(revbuf_size);
	 setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));

    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(chandata->netSrcInfo.port);
    server_addr.sin_addr.s_addr = INADDR_ANY;
	printf("****server_socket=%d,filesave_fla=%d handle_pback_tcp_sev Listening  (IP: %x) port %d,recd_chan_num=%d,client_max=%5d\n",server_socket,current_recd_info[chandata->recd_chan_num].filesave_flag, chaninfo[chandata->recd_chan_num].ipaddr, chandata->netSrcInfo.port,chandata->recd_chan_num,client_max);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("pback-bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }
	 
	 
	   pthread_t client_thread[5];
	
	 struct sockaddr_in client_addr;
	 socklen_t client_len = sizeof(client_addr);
    int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
	 setsockopt(client_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(client_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
    if (client_socket < 0) {
        perror("accept");
      //  continue;
      current_recd_info[chandata->recd_chan_num].fileplback_flag = 0;
    }


	
		if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
		{
			sendsocket_info[chandata->pback_flag] =client_socket;
			
			cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
			cur_back_info.rechan[chandata->pback_flag] = chandata->recd_chan_num;
			printf("client_num=%d,chandata->recd_chan_num=%d,chandata->pback_flag=%d,fileplback_flag=%d\n",client_num,chandata->recd_chan_num,chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag]);
			
		}
		else
		{
			// 创建线程处理客户端
	        chandata->ipinfo[chandata->pback_flag] = malloc(sizeof(IP_INFO_s));
	       // int *client_fd = malloc(sizeof(int));
	       // *client_fd = client_socket;
	        chandata->ipinfo[chandata->pback_flag]->socket_info = client_socket;
	        
	        chandata->ipinfo[chandata->pback_flag]->ipaddr = server_addr.sin_addr.s_addr;
	        chandata->ipinfo[chandata->pback_flag]->port = client_addr.sin_port;
			chandata->ipinfo[chandata->pback_flag]->chan_num = chandata->recd_chan_num;
			cur_back_info.fileplback_flag[chandata->pback_flag] = 1;
			cur_back_info.rechan[chandata->pback_flag] = chandata->recd_chan_num;
			
		
			printf("client_num=%d,chandata->recd_chan_num=%d,chandata->pback_flag=%d,fileplback_flag=%d\n",client_num,chandata->recd_chan_num,chandata->pback_flag,cur_back_info.fileplback_flag[chandata->pback_flag] );
	       // printf("ipinfo->socket_info=%d,ipinfo->port=%x,ipinfo->ipaddr=%x,client_socket=%d,client_num=%d\n",ipinfo->socket_info,ipinfo->port,ipinfo->ipaddr,client_socket,client_num);
	       //&b
	        if (pthread_create(&client_thread[client_num], NULL, handle_40G_net_pback_client, chandata) != 0) {
	            perror("pthread_create");
	            close(client_socket);
	        }
			

	 	}
	
	sleep(1);
	 
	if(current_recd_info[chandata->recd_chan_num].filesave_flag == 1)//表示正在记录
	{
		while(cur_back_info.fileplback_flag[chandata->pback_flag])
		{
			usleep(100000);
			//printf("fileplback_flag=%d,chandata->pback_flag=%d\n",cur_back_info.fileplback_flag[chandata->pback_flag],chandata->pback_flag);
		}
		printf("->fileplback_flag[0]=%d,fileplback_flag=%d,chandata->pback_flag=%d\n",cur_back_info.fileplback_flag[0],cur_back_info.fileplback_flag[chandata->pback_flag],chandata->pback_flag);
	}
	else
	{
	 	pthread_join(client_thread[client_num], NULL);
	}
	free(arg);
printf("*******handle_40G_netcmd_pback chandata->pback_flag=%d,server_socket=%d\n",chandata->pback_flag,server_socket);
		
    close(server_socket);
	printf("*******handle_40G_netcmd_pback chandata->pback_flag=%d,server_socket=%d\n",chandata->pback_flag,server_socket);
	
}

