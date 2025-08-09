#include "../global.h"

void *handle_40G_netcmd_recode(void *arg);
void *handle_40G_netcmd_recode3(void *arg);


void *Net_record_thread(void * arg)
{
	//char chan_num = *(char *)arg;
	 IP_INFO_s client_socket ;
    float rate;
    time_t diff;
    key_t key_thread;
    int msgqid_thread;
	struct msqid_ds status;
    struct NRmsgbuf rbuf;
   	int recdnum = 0;
	 memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));
    key_thread = ftok(".", client_socket.chan_num+10);
    msgqid_thread = msgget(key_thread, IPC_CREAT | 0666);
	time_diff mtext;
	UINT64 file_len_num=0;
	nice(-19);

	io_context_t ctx;
	struct iocb cb;
	struct iocb *cbs = &cb;
	struct io_event events[1];
	 memset(&ctx, 0, sizeof(ctx));
    if (io_setup(1, &ctx) < 0) {  // 初始化支持 1 个事件的 aio 上下文
        perror("io_setup 失败");
        exit(EXIT_FAILURE);
    }
/*
	cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(client_socket.chan_num+3, &mask); // 将CPU1添加到集合中

	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}
	*/


	printf("Net_record_threads start key_thread= %d,chan_num=%d\n",key_thread,client_socket.chan_num);
    while ((!rcv_exit[0]))
    {
    //	msgctl(msgqid_thread,IPC_STAT,&status);
	//	printf("Messages in queue:%ld\n",status.msg_qnum);
	//	printf("Bytes used:%lu\n",status.msg_cbytes);
		//printf("Max bytes allowed:%lu\n",status.msg_qbytes);
        msgrcv(msgqid_thread, &rbuf, sizeof( struct NRmsgbuf), 0, 0);
		recdnum++;
	//	printf("--recdnum=%d,rbuf.endflag=%x\n",recdnum,rbuf.endflag);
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
		 #ifdef  FILE_FFWR
		if(output_file[client_socket.chan_num] != NULL)
		{
			 pthread_mutex_lock(&file_mutex[client_socket.chan_num]);
			fseek(output_file[client_socket.chan_num], 0, SEEK_END);  // 将指针移到文件末尾
			 fwrite(&rbuf.timestamp, 3*sizeof(UINT64), 1,output_file[client_socket.chan_num]);
	    	fwrite(rbuf.ptraddr, NET_FRAME_MAX_LEN, 1, output_file[client_socket.chan_num]);
			
			pthread_mutex_unlock(&file_mutex[client_socket.chan_num]);
			free(rbuf.ptraddr);
			rbuf.ptraddr = NULL;
		}
		#else
		#if 0
		if(file_fd[client_socket.chan_num] != -1)
		{
			 pthread_mutex_lock(&file_mutex[client_socket.chan_num]);
			lseek(file_fd[client_socket.chan_num],0L,SEEK_END);  // 将指针移到文件末尾
			// write(file_fd[client_socket.chan_num],rbuf.ptraddr,&rbuf.timestamp, 3*sizeof(UINT64));
	    	write(file_fd[client_socket.chan_num],rbuf.ptraddr, NET_FRAME_MAX_LEN);
			
			pthread_mutex_unlock(&file_mutex[client_socket.chan_num]);
			free(rbuf.ptraddr);
			rbuf.ptraddr = NULL;
		}

		#else
		if(file_fd[client_socket.chan_num] != -1)
		{
				file_len_num+=NET_FRAME_MAX_LEN;
				ftruncate(file_fd[client_socket.chan_num],file_len_num);
		
				//io_prep_pwrite(file_fd[chan_num],&sbuf1.timestamp, 3*sizeof(UINT64));
				io_prep_pwrite(&cb, file_fd[client_socket.chan_num], (void *)rbuf.ptraddr, NET_FRAME_MAX_LEN, file_len_num-NET_FRAME_MAX_LEN);  // 准备异步写：从 map_addr 写入到 dest_fd 的偏移 0
			    // 注意：map_addr 来自 mmap，已自然对齐；FILE_SIZE 是 BLOCK_SIZE 的倍数，确保 O_DIRECT 兼容
				//printf("file_len_num=%x,%x,%x\n",file_len_num,SRImmp.ibmap[0],SRImmp.ibmap[1]);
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
		free((void *)rbuf.ptraddr);
			rbuf.ptraddr =0;// NULL;	
				#endif
		#endif
		
		
	//	diff = mtext.e_time - mtext.s_time;
    //    rate = 1024*1.0/diff;
     //   rate = rate*1024*1024*1000;
      //  printf("%6.2f Mb/s",rate);
    }

	 io_destroy(ctx);
	printf("Net_record_thread  over rbuf.endflag=%x,chan_num=%d\n",rbuf.endflag,client_socket.chan_num);
	 pthread_exit(NULL);
}




void *handle_40G_net_recode_client(void *arg) 
{
   // int client_socket = *(int *)arg;

	printf("----start---handle_40G_net_recode_client\n");

   
    IP_INFO_s client_socket ;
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

	UINT64 revlen=0;
	UINT64 fileoffset = 0;
	void *addr=NULL;
	size_t map_size = 0;
	int  i = 0;
	 pthread_attr_t b; //线程属性
	   pthread_attr_init(&b);  //初始化线程属性
	   pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性
	 struct NRmsgbuf sbuf;
	time_diff mtext;
	 
    memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));
    
   // char buffer[MAX_PACKET_SIZE];
    ssize_t bytes_received = 0,tbytes_received = 0;


	char chan_num = client_socket.chan_num;
/*	  cpu_set_t mask;
CPU_ZERO(&mask); // 清空CPU集合
CPU_SET(client_socket.chan_num+6, &mask); // 将CPU1添加到集合中

if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
perror("pthread_setaffinity_np");
}*/

	key_t key;
	int msgqid;
	pthread_t record_thread;

	key = ftok(".", chan_num+10);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	msgctl(msgqid,IPC_RMID,NULL);
	msgqid = msgget(key, 0666 | IPC_CREAT);

	struct msqid_ds status;
	msgctl(msgqid,IPC_STAT,&status);
	while(status.msg_qnum>0)
	{
		msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
		msgctl(msgqid,IPC_STAT,&status);
	}
	
	sbuf.mtype = 1;
	sbuf.endflag = 0;
	if (pthread_create(&record_thread, NULL, Net_record_thread, arg) != 0) {
		  perror("pthread_create");   
	  }
	//struct msqid_ds status;
	//msgctl(msgqid,IPC_STAT,&status);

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
   
	/*	     cpu_set_t mask;
CPU_ZERO(&mask); // 清空CPU集合
CPU_SET(chan_num, &mask); // 将CPU1添加到集合中

if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
perror("pthread_setaffinity_np");
}
*/
	
   	  // 文件描述符集合
    fd_set read_fds;
    int max_fd;
	int activity;
	 struct timeval timeout; // 超时设置
	 // 设置超时时间
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;//1000;//1ms
/******test*********/
		time_t diff;
		 float rate;
		char testtflag=0;
		printf("-------handle_40G_net_recode_client\n");
		char *ptr = NULL;
	// 接收数据并
    while(chaninfo[chan_num].rec_flag)
    {

		 // 每次循环重新初始化文件描述符集合
        FD_ZERO(&read_fds);

        // 添加监听套接字到集合
        FD_SET(client_socket.socket_info, &read_fds);
		max_fd = client_socket.socket_info;

	
		  activity = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);

        if (activity < 0) {
            perror("Select error");
            break;
        }

        // 如果超时，继续等待
        if (activity == 0) {
			// printf("rec_flag=%d,chan_num=%d!\n",chaninfo[chan_num].rec_flag,chan_num);
            continue;
        }

		if(FD_ISSET(client_socket.socket_info, &read_fds)) 
		 {
		 if(testtflag == 0)
		 	{
		 	time(&mtext.s_time);
			printf("test ---sbuf.mtext.s_time =%d\n",mtext.s_time);
			testtflag = 1;
		 	}
		 	
			if(ptr == NULL)
		 		{
				 #ifdef  FILE_FFWR
				 	ptr=malloc(NET_FRAME_MAX_LEN);
				 #else
				if(posix_memalign((void **)&ptr,4096,NET_FRAME_MAX_LEN))
				{
					printf("posix_memalign err\n");
				}
		 	#endif
				//ptr= NETPrecbuf[NETP_num][NETP_write[NETP_num]];
				//NETP_write[NETP_num]++;
				//if(NETP_write[NETP_num] >= NETPLMAX)
					//NETP_write[NETP_num]=0;
		 		}	
		 	ret =  read(client_socket.socket_info, ptr+revlen, chaninfo[chan_num].reclength-revlen);
			
			  
			if(ret <= 0)
			{
			if(ptr!= NULL)
				free(ptr);
			ptr=NULL;
				break;
			}
			revlen += ret;
		//	printf("ret = %d,revlen=%x\n",ret,revlen);
			if(revlen < chaninfo[chan_num].reclength)
			{
				continue;
			}
			if(revlen != chaninfo[chan_num].reclength)
				printf("revlen==%x,chaninfo[chan_num].reclength=%x\n",revlen,chaninfo[chan_num].reclength);
			if(revlen < chaninfo[chan_num].reclength)
			{
				if(revlen > 4)
				{

				printf("revlen = %x,%x,%x,%x,%x\n",revlen,ptr[0],ptr[1],ptr[revlen-2],ptr[revlen-1]);
				   
					if((ptr[0] == 0xea)&&(ptr[1] == 0xea)&&(ptr[revlen-2] == 0x78)&&(ptr[revlen-1] == 0x56))
					{
						//full
					}
					else
					{
						continue;
					}
				}	
				
			}
			// bytes_received = recv(client_socket.socket_info, (char*)&rev_cmd_req+tbytes_received, sizeof(RM_CMD_REQ_S)-tbytes_received, 0)
			
			 gettimeofday(&tv, NULL); // 获取当前时间
			timestamp = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
			// 获取当前时间戳
			/*
			    struct timespec ts;
			    clock_gettime(CLOCK_MONOTONIC, &ts);
			    uint64_t timestamp = ts.tv_sec * 1000 + ts.tv_nsec / 1e6;*/
			    // 写入网络0通道文件

			sbuf.length = revlen;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0xaa55;
	   		sbuf.ptraddr = (UINT64)ptr;
			ptr=NULL;
	  		 #ifdef  FILE_FFWR
		   if(output_file[chan_num] == NULL)
		   	#else
			  if(file_fd[chan_num] == -1)
			#endif
	        {
	                // 打开输出文件
	            memset(filename,0,FILENAME_LENGTH);
					//if((chaninfo[chan_num].recd_chan_num == 8)||(chaninfo[chan_num].recd_chan_num==9)||(chaninfo[chan_num].recd_chan_num==10))
	          // sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,3, chaninfo[chan_num].ipaddr,timestamp);
				//	else
	            sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,chaninfo[chan_num].recd_chan_num, chaninfo[chan_num].ipaddr,0/*timestamp*/);
				
				 //sprintf(filename, "/%s/F%x_start",FISAVEDIR,chaninfo[chan_num].recd_chan_num);
	          //  printf("1filename=%s\n",filename);
				 pthread_mutex_lock(&file_mutex[chan_num]);
				 #ifdef  FILE_FFWR
	            output_file[chan_num] = fopen(filename,"wb+");//"wb+" "rb+"
	            if (!output_file[chan_num]) {
					 pthread_mutex_unlock(&file_mutex[chan_num]);
	                perror("fopen");
	                exit(EXIT_FAILURE);
	            }
				#else
				file_fd[chan_num]=open(filename,O_RDWR | O_CREAT | O_DIRECT|O_TRUNC,0644);//O_DIRECT
				 
				#endif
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
				fileoffset = 0;
				file_len_num = 0;
				 printf("1filename=%s over\n",filename);
			//	printf("revlen = %x,%x,%x,%x,%x,%x,%x,%x,%x\n",revlen,save_data.recbuf[0],save_data.recbuf[1],save_data.recbuf[revlen-2],save_data.recbuf[revlen-1],
				//	save_data.recbuf[4],save_data.recbuf[5],save_data.recbuf[6],save_data.recbuf[7]);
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
	               
					
					//printf("file_len_num=%d,times100tamp=%lu,offset=%d,timestamp=%lu\n",file_len_num,current_recd_info[chan_num].times100tamp,recfnum_offset[rectimestamp_r],timestamp);
					//printf("revlen = %x,%x,%x,%x,%x,%x,%x,%x,%x\n",revlen,sbuf.save_data.recbuf[0],sbuf.save_data.recbuf[1],sbuf.save_data.recbuf[revlen-2],sbuf.save_data.recbuf[revlen-1],
					//sbuf.save_data.recbuf[4],sbuf.save_data.recbuf[5],sbuf.save_data.recbuf[6],sbuf.save_data.recbuf[7]);
				   
				 //  rectimestamp[rectimestamp_w] = timestamp;
				 //  rectimestamp_w--;
				  // memmove(rectimestamp, rectimestamp + 1, rectimestamp_w * sizeof(rectimestamp[0]));
	                
	            }
				current_recd_info[chan_num].sum_num_offset = fnum_offset;//当前存储的总帧数

	        }
	       	
		//printf("file_len_num=%x,fileoffset=%x\n",file_len_num,fileoffset);
			file_len_num += (revlen+3*sizeof(UINT64));

			boad_status.uiRecdPkgSize[chan_num] = file_len_num;

			fileoffset+= (revlen+3*sizeof(UINT64));//ce shi yong 
			//ftruncate(file_fd[chan_num],file_len_num);
			//lseek(file_fd[chan_num],file_len_num,SEEK_SET);
/*
			pthread_mutex_lock(&file_mutex[chan_num]);
			
			long sys_page_size = sysconf(_SC_PAGESIZE);

			void *ptr=NULL;
			if(posix_memalign(&ptr,4096,sizeof(NETFILE_RECD_INFO)))
			{
				printf("posix_memalign err\n");
			}
			lseek(file_fd[chan_num],0L,SEEK_END);//sizeof(NETFILE_RECD_INFO)
		//	memcpy(ptr,&sbuf.save_data,sbuf.save_data.length+2*sizeof(UINT64));
			int wret =0;// write(file_fd[chan_num],ptr,sizeof(NETFILE_RECD_INFO));//sbuf.save_data.length+2*sizeof(UINT64)
			
			//printf("wret=%d,sector_size=%x,ptr=%x,%x\n",wret,sys_page_size,ptr,sizeof(NETFILE_RECD_INFO));
			if(wret == -1)
			{printf("write failed %d:%s\n",errno,strerror(errno));
				if(errno == EINVAL)
				{
					fprintf(stderr,"EI\n");
				}
			}
			free(ptr);
			pthread_mutex_unlock(&file_mutex[chan_num]);
			*/
			//fileoffset = ((file_len_num-(revlen+2*sizeof(UINT64)))/MAP_CHUNK)*MAP_CHUNK;

			//map_size=file_len_num-fileoffset;
			
			
			//	printf("sbuf.save_data.length=%d\n",sbuf.save_data.length);
		//	addr = mmap(NULL,map_size,PROT_READ | PROT_WRITE,MAP_SHARED | MAP_NORESERVE,file_fd[chan_num],fileoffset);
		//	if(addr == MAP_FAILED)
		//	{
		//		printf("------mmap err\n");
		//	}
			

		//	printf("1fileoffset=%x,map_size=%x\n",fileoffset,map_size);
			//memcpy(addr+file_len_num-fileoffset-(revlen+2*sizeof(UINT64)),&sbuf.save_data,sbuf.save_data.length+2*sizeof(UINT64));
		//	printf("2fileoffset=%x,map_size=%x\n",fileoffset,map_size);
		//	msync(addr,map_size,MS_ASYNC);
			
		//	munmap(addr,map_size);
		
		//if(current_recd_info[client_socket.chan_num].fileplback_flag>0)
		//	printf("--sun_frame=%d,%d\n",current_recd_info[chan_num].sum_num_offset,fnum_offset);
	
			// pthread_mutex_lock(&file_mutex[chan_num]);
	       // fseek(output_file[chan_num], 0, SEEK_END);  // 将指针移到文件末尾
	     //     fseek(output_file[chan_num], ((fnum_offset-1)*sizeof(NETFILE_RECD_INFO)), SEEK_SET); 
	     //   fwrite(&sbuf.save_data,sizeof(NETFILE_RECD_INFO), 1, output_file[chan_num]);

			if(fnum_offset >= 100)
			{
				//fnum_offset=0;
			}
			//sbuf.endflag = 0;
		sbuf.mtype = 1;
			msgctl(msgqid,IPC_STAT,&status);
		//	if(status.msg_qnum>(NETPLMAX-1))
			//	 printf("RECODE[%d] : msg_qnum=%d\n",chan_num,status.msg_qnum);
			while(status.msg_qnum>400)//(NETPLMAX-1)
			{
				usleep(10);
				msgctl(msgqid,IPC_STAT,&status);
				if(chaninfo[chan_num].rec_flag== 0)
				{
					printf("Messages in queue:%ld\n",status.msg_qnum);
					break;
				}
			}
			for(i = 0; i < RM_MAX_CHAN_NUM; i++)
			{
				if((cur_back_info.rechan[i] == chan_num)&&(cur_back_info.fileplback_flag[i] == 1))
				{
					ret = send(sendsocket_info[i],(const void *)sbuf.ptraddr,NET_FRAME_MAX_LEN,0 );
					if (ret < 0)
					{
						cur_back_info.fileplback_flag[i] = 0;
						cur_back_info.rechan[i] = 0;
						printf("ret=%d\n",ret);
					}
				}
			}
				
		msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

		  //刷新到硬盘
	       // fflush(output_file[chan_num]);
	       // fsync(fileno(output_file[chan_num]));
			
			// pthread_mutex_unlock(&file_mutex[chan_num]);
			// file_len_num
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
        printf("RECODE[%d] : %0.2f MB/s,msg_qnum=%d\n",chan_num,rate,status.msg_qnum);
		fileoffset=0;
		 	}
		
			 revlen = 0;
		 }
   }
			sbuf.length = 0;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0x55aa;
			// pthread_mutex_lock(&file_mutex[chan_num]);
//fwrite(&sbuf.save_data, 3*sizeof(UINT64)/*sizeof(NETFILE_RECD_INFO)*/, 1, output_file[chan_num]);
			msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

//pthread_mutex_unlock(&file_mutex[chan_num]);


//	sbuf.endflag = 1;
	//msgsnd(msgqid, &sbuf, sizeof(struct Hmsgbuf), 0);

	pthread_join(record_thread, NULL);

	#ifdef  FILE_FFWR
	 if(output_file[chan_num] != NULL)
    {printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
    	if(current_recd_info[chan_num].fileplback_flag == 0)//文件正在回放不关闭文件
    	{
	        // 关闭输出文件
	        fclose(output_file[chan_num]);
	        output_file[chan_num] = NULL;
    	}
        current_recd_info[chan_num].filesave_flag = 0; 
        fnum_offset = 0;
		rectimestamp_w = 0;
		rectimestamp_r = 1;
    }
#else
	if(file_fd[chan_num] != -1)
		{printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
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

#endif
	chaninfo[chan_num].rec_flag = 0;
    close(client_socket.socket_info);
  
	
#if 0
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("accept");
            continue;
        }

        // 创建线程处理客户端
        IP_INFO_s*  ipinfo = malloc(sizeof(IP_INFO_s));
       // int *client_fd = malloc(sizeof(int));
       // *client_fd = client_socket;
        ipinfo->socket_info = client_socket;
        
        ipinfo->ipaddr = server_addr.sin_addr.s_addr;
        ipinfo->port = client_socket.port;
        printf("ipinfo->socket_info=%d,ipinfo->port=%x,ipinfo->ipaddr=%x,client_socket=%d\n",ipinfo->socket_info,ipinfo->port,ipinfo->ipaddr,client_socket);
        
        pthread_t client_thread;
        if (pthread_create(&client_thread, &b, handle_cmd_client, ipinfo) != 0) {
            perror("pthread_create");
            close(client_socket);
        }
    }

    close(server_socket);
	#endif

	
	printf("1handle_40G_net_recode_client over\n");
	free(arg);
	printf("handle_40G_net_recode_client over\n");
    pthread_exit(NULL);
}



void *handle_40G_netcmd_recode1(void *arg)
{
	char chan_num = *(char *)arg;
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

	UINT64 revlen=0;
	UINT64 fileoffset = 0;
	void *addr=NULL;
	size_t map_size = 0;

	 pthread_attr_t b; //线程属性
	   pthread_attr_init(&b);  //初始化线程属性
	   pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性
	// struct Hmsgbuf sbuf;


/*	 key_t key;
    int msgqid;
	pthread_t record_thread;

    key = ftok(".", chan_num+1);
    msgqid = msgget(key, 0666 | IPC_CREAT);
    sbuf.mtype = 1;
	sbuf.endflag = 0;
   	 if (pthread_create(&record_thread, &b, Net_record_thread, arg) != 0) {
			perror("pthread_create");   
		}

	 printf("pthread_create1 key=%d \n",key); */  
	 
	/*
	  cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chan_num, &mask); // 将CPU1添加到集合中

	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/
	system(" sysctl -w kernel.msgmax=5242880");
	system("sysctl -w kernel.msgmnb=2000000000");
	int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        pthread_exit(NULL);
    }
	current_recd_info[chan_num].filesave_flag = 1;
    // 设置 SO_REUSEADDR 选项
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR|SO_REUSEPORT, &opt, sizeof(opt));
	int revbuf_size = NET_FRAME_MAX_LEN*4;
	socklen_t len = sizeof(revbuf_size);
	 setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;

    server_addr.sin_port = htons(chaninfo[chan_num].port);//htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;//chaninfo[chan_num].ipaddr;//INADDR_ANY;//chaninfo[chan_num].ipaddr;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("recode-bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }

    printf("handle_40G_netcmd_recode Listening  (IP: %x) port 0x%x,revlen=%x,NET_FRAME_MAX_LEN=%x\n", chaninfo[chan_num].ipaddr, chaninfo[chan_num].port,chaninfo[chan_num].reclength,NET_FRAME_MAX_LEN);
	 /*struct sockaddr_in client_addr;
	 socklen_t client_len = sizeof(client_addr);
	int client_socket=0;
	
    client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
    if (client_socket < 0) {
        perror("accept");
      //  continue;
      chaninfo[chan_num].rec_flag = 0;
    }*/
   
	pthread_t client_thread[5];
	int client_num = 0;
	int client_max = 0;
	  if(chan_num == 3)//3是40G的
	  	{
			client_max = 2;
	  }
	  else
	  	client_max =1 ;


	  	
		
	  while ((!rcv_exit[0])) 
	{
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);

		 setsockopt(client_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(client_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
	 
        if (client_socket < 0) {
            perror("accept");
            continue;
        }

        // 创建线程处理客户端
        IP_INFO_s*  ipinfo = malloc(sizeof(IP_INFO_s));
       // int *client_fd = malloc(sizeof(int));
       // *client_fd = client_socket;
        ipinfo->socket_info = client_socket;
        
        ipinfo->ipaddr = server_addr.sin_addr.s_addr;
        ipinfo->port = client_addr.sin_port;


		 if(client_max == 2)
		{
		if(client_num == 0)
			{
				//chan_num = 3;
			}
		else if(client_num == 1)
			chan_num = 8;
		else if(client_num == 2)
			chan_num = 9;
			else if(client_num == 3)
			chan_num = 10;
		}
	
		chaninfo[chan_num].rec_flag = 1;
		ipinfo->chan_num = chan_num;
		client_num++;
		

	
      //  printf("ipinfo->socket_info=%d,ipinfo->port=%x,ipinfo->ipaddr=%x,client_socket=%d,client_num=%d\n",ipinfo->socket_info,ipinfo->port,ipinfo->ipaddr,client_socket,client_num);
        
     //&b
        if (pthread_create(&client_thread[client_num], NULL, handle_40G_net_recode_client, ipinfo) != 0) {
            perror("pthread_create");
            close(client_socket);
        }
			if(client_num >= client_max)
			break;
		
    }
	sleep(1);
	  printf("handle_40G_netcmd_recode0 over,chan_num=%d,client_num=%d\n",chan_num,client_num);
	 for(int i = 0; i < client_num; i++)
	 	pthread_join(client_thread[i+1], NULL);

	 printf("handle_40G_netcmd_recode 1over,chan_num=%d\n",chan_num);
	free(arg);
    close(server_socket);
	chaninfo[chan_num].rec_flag = 0;
	 printf("handle_40G_netcmd_recode 2over,chan_num=%d\n",chan_num);

	// Delete_File();
	  pthread_exit(NULL);
}





void *handle_40G_netcmd_recode(void *arg)
{
	char chan_num = *(char *)arg;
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
	int i =0;
	char filename[FILENAME_LENGTH];

	UINT64 revlen=0;
	UINT64 fileoffset = 0;
	void *addr=NULL;
	size_t map_size = 0;

	pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性
	// struct Hmsgbuf sbuf;


/*	 key_t key;
    int msgqid;
	pthread_t record_thread;

    key = ftok(".", chan_num+1);
    msgqid = msgget(key, 0666 | IPC_CREAT);
    sbuf.mtype = 1;
	sbuf.endflag = 0;
   	 if (pthread_create(&record_thread, &b, Net_record_thread, arg) != 0) {
			perror("pthread_create");   
		}

	 printf("pthread_create1 key=%d \n",key); */  
	 
	/*
	  cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chan_num, &mask); // 将CPU1添加到集合中

	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/
	system(" sysctl -w kernel.msgmax=5242880");
	system("sysctl -w kernel.msgmnb=2000000000");
	int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        pthread_exit(NULL);
    }
	current_recd_info[chan_num].filesave_flag = 1;
    // 设置 SO_REUSEADDR 选项
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR|SO_REUSEPORT, &opt, sizeof(opt));
	int revbuf_size = NET_FRAME_MAX_LEN*4;
	socklen_t len = sizeof(revbuf_size);
	 setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;

    server_addr.sin_port = htons(chaninfo[chan_num].port);//htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;//chaninfo[chan_num].ipaddr;//INADDR_ANY;//chaninfo[chan_num].ipaddr;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("recode-bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }

    printf("handle_40G_netcmd_recode Listening  (IP: %x) port 0x%x,revlen=%x,NET_FRAME_MAX_LEN=%x\n", chaninfo[chan_num].ipaddr, chaninfo[chan_num].port,chaninfo[chan_num].reclength,NET_FRAME_MAX_LEN);
	 /*struct sockaddr_in client_addr;
	 socklen_t client_len = sizeof(client_addr);
	int client_socket=0;
	
    client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
    if (client_socket < 0) {
        perror("accept");
      //  continue;
      chaninfo[chan_num].rec_flag = 0;
    }*/
   
	pthread_t client_thread[5];
	int client_num = 0;
	int client_max = 0;
	

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);

	setsockopt(client_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
 	setsockopt(client_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
 
    if (client_socket < 0) {
        perror("accept");
       // continue;
    }

    // 创建线程处理客户端
    IP_INFO_s*  ipinfo = malloc(sizeof(IP_INFO_s));
   // int *client_fd = malloc(sizeof(int));
   // *client_fd = client_socket;
    ipinfo->socket_info = client_socket;
    
    ipinfo->ipaddr = server_addr.sin_addr.s_addr;
    ipinfo->port = client_addr.sin_port;
	ipinfo->chan_num = chan_num;
	chaninfo[chan_num].rec_flag = 1;
	time_diff mtext;
	 struct NRmsgbuf sbuf;
	key_t key;
	int msgqid;
	pthread_t record_thread;

	key = ftok(".", chan_num+10);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	msgctl(msgqid,IPC_RMID,NULL);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	sbuf.mtype = 1;
	sbuf.endflag = 0;

	
	struct msqid_ds status;
	msgctl(msgqid,IPC_STAT,&status);
	while(status.msg_qnum>0)
	{
		msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
		msgctl(msgqid,IPC_STAT,&status);
	}
	
	if (pthread_create(&record_thread, NULL, Net_record_thread, ipinfo) != 0) {
		  perror("pthread_create");   
	  }
	
	//msgctl(msgqid,IPC_STAT,&status);

	status.msg_qbytes = 2000000000;//924288000;
	msgctl(msgqid,IPC_SET,&status);
	msgctl(msgqid,IPC_STAT,&status);
	printf("Messages in queue:%ld\n",status.msg_qnum);
	printf("Bytes used:%lu\n",status.msg_cbytes);
	printf("Max bytes allowed:%lu\n",status.msg_qbytes);
	printf("--pthread_create1 key=%d,chan_num=%d \n",key,chan_num);

	  // 文件描述符集合
    fd_set read_fds;
    int max_fd;
	int activity;
	struct timeval timeout; // 超时设置
	// 设置超时时间
	timeout.tv_sec = 1;
	timeout.tv_usec = 0;//1000;//1ms
	/******test*********/
	time_t diff;
	float rate;
	char testtflag=0;
	printf("-------handle_40G_net_recode_client\n");
	char *ptr = NULL;
	//struct NRmsgbuf sbuf;
     while(chaninfo[chan_num].rec_flag)
    {

		 // 每次循环重新初始化文件描述符集合
        FD_ZERO(&read_fds);

        // 添加监听套接字到集合
        FD_SET(client_socket, &read_fds);
		max_fd = client_socket;

	
		  activity = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);

        if (activity < 0) {
            perror("Select error");
            break;
        }

        // 如果超时，继续等待
        if (activity == 0) {
			// printf("rec_flag=%d,chan_num=%d!\n",chaninfo[chan_num].rec_flag,chan_num);
            continue;
        }

		if(FD_ISSET(client_socket, &read_fds)) 
		 {
		 if(testtflag == 0)
		 	{
		 	time(&mtext.s_time);
			printf("test ---sbuf.mtext.s_time =%d\n",mtext.s_time);
			testtflag = 1;
		 	}
		 	
			if(ptr == NULL)
		 		{
				 #ifdef  FILE_FFWR
				 	ptr=malloc(NET_FRAME_MAX_LEN);
				 #else
				if(posix_memalign((void **)&ptr,4096,NET_FRAME_MAX_LEN))
				{
					printf("posix_memalign err\n");
				}
		 	#endif
				//ptr= NETPrecbuf[NETP_num][NETP_write[NETP_num]];
				//NETP_write[NETP_num]++;
				//if(NETP_write[NETP_num] >= NETPLMAX)
					//NETP_write[NETP_num]=0;
		 		}	
		 	ret =  read(client_socket, ptr+revlen, chaninfo[chan_num].reclength-revlen);
			
			  
			if(ret <= 0)
			{
				if(ptr!= NULL)
				free(ptr);
				ptr=NULL;
				break;
			}
			revlen += ret;
		//	printf("ret = %d,revlen=%x\n",ret,revlen);
			if(revlen < chaninfo[chan_num].reclength)
			{
				continue;
			}
			if(revlen != chaninfo[chan_num].reclength)
				printf("revlen==%x,chaninfo[chan_num].reclength=%x\n",revlen,chaninfo[chan_num].reclength);
			if(revlen < chaninfo[chan_num].reclength)
			{
				if(revlen > 4)
				{

				printf("revlen = %x,%x,%x,%x,%x\n",revlen,ptr[0],ptr[1],ptr[revlen-2],ptr[revlen-1]);
				   
					if((ptr[0] == 0xea)&&(ptr[1] == 0xea)&&(ptr[revlen-2] == 0x78)&&(ptr[revlen-1] == 0x56))
					{
						//full
					}
					else
					{
						continue;
					}
				}	
				
			}
			// bytes_received = recv(client_socket, (char*)&rev_cmd_req+tbytes_received, sizeof(RM_CMD_REQ_S)-tbytes_received, 0)
			
			 gettimeofday(&tv, NULL); // 获取当前时间
			timestamp = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
			// 获取当前时间戳
			/*
			    struct timespec ts;
			    clock_gettime(CLOCK_MONOTONIC, &ts);
			    uint64_t timestamp = ts.tv_sec * 1000 + ts.tv_nsec / 1e6;*/
			    // 写入网络0通道文件

			sbuf.length = revlen;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0xaa55;
	   		sbuf.ptraddr = (UINT64)ptr;
			ptr=NULL;
	  		 #ifdef  FILE_FFWR
		   if(output_file[chan_num] == NULL)
		   	#else
			  if(file_fd[chan_num] == -1)
			#endif
	        {
	                // 打开输出文件
	            memset(filename,0,FILENAME_LENGTH);
					//if((chaninfo[chan_num].recd_chan_num == 8)||(chaninfo[chan_num].recd_chan_num==9)||(chaninfo[chan_num].recd_chan_num==10))
	          // sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,3, chaninfo[chan_num].ipaddr,timestamp);
				//	else
	            sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,chaninfo[chan_num].recd_chan_num,0/* chaninfo[chan_num].ipaddr*/,0/*timestamp*/);
				
				 //sprintf(filename, "/%s/F%x_start",FISAVEDIR,chaninfo[chan_num].recd_chan_num);
	          //  printf("1filename=%s\n",filename);
				 pthread_mutex_lock(&file_mutex[chan_num]);
				 #ifdef  FILE_FFWR
	            output_file[chan_num] = fopen(filename,"wb+");//"wb+" "rb+"
	            if (!output_file[chan_num]) {
					 pthread_mutex_unlock(&file_mutex[chan_num]);
	                perror("fopen");
	                exit(EXIT_FAILURE);
	            }
				#else
				file_fd[chan_num]=open(filename,O_RDWR | O_CREAT | O_DIRECT|O_TRUNC,0644);//O_DIRECT
				 
				#endif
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
				fileoffset = 0;
				file_len_num = 0;
				 printf("1filename=%s over\n",filename);
			//	printf("revlen = %x,%x,%x,%x,%x,%x,%x,%x,%x\n",revlen,save_data.recbuf[0],save_data.recbuf[1],save_data.recbuf[revlen-2],save_data.recbuf[revlen-1],
				//	save_data.recbuf[4],save_data.recbuf[5],save_data.recbuf[6],save_data.recbuf[7]);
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
	       	
		//printf("file_len_num=%x,fileoffset=%x\n",file_len_num,fileoffset);
			file_len_num += (revlen+3*sizeof(UINT64));

			boad_status.uiRecdPkgSize[chan_num] = file_len_num;

			fileoffset+= (revlen+3*sizeof(UINT64));//ce shi yong 
			

			if(fnum_offset >= 100)
			{
				//fnum_offset=0;
			}
			//sbuf.endflag = 0;
			sbuf.mtype = 1;
			msgctl(msgqid,IPC_STAT,&status);
		//	if(status.msg_qnum>(NETPLMAX-1))
			//	 printf("RECODE[%d] : msg_qnum=%d\n",chan_num,status.msg_qnum);
			while(status.msg_qnum>2000)//(NETPLMAX-1)
			{
				usleep(10);
				msgctl(msgqid,IPC_STAT,&status);

				if(chaninfo[chan_num].rec_flag== 0)
				{
					printf("Messages in queue:%ld\n",status.msg_qnum);
					break;
				}
			}
			for(i = 0; i < RM_MAX_CHAN_NUM; i++)
			{
				if((cur_back_info.rechan[i] == chan_num)&&(cur_back_info.fileplback_flag[i] == 1))
				{
					ret = send(sendsocket_info[i],(const void *)sbuf.ptraddr,NET_FRAME_MAX_LEN,0 );
					if (ret < 0)
					{
						cur_back_info.fileplback_flag[i] = 0;
						cur_back_info.rechan[i] = 0;
						printf("ret=%d\n",ret);
					}
				}
			}
				
			msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

			//刷新到硬盘
			// fflush(output_file[chan_num]);
			// fsync(fileno(output_file[chan_num]));

			// pthread_mutex_unlock(&file_mutex[chan_num]);
			// file_len_num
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
				printf("RECODE[%d] : %0.2f MB/s,msg_qnum=%d\n",chan_num,rate,status.msg_qnum);
				fileoffset=0;
			}

			revlen = 0;
		}
   }
	sbuf.length = 0;
	sbuf.timestamp = timestamp;
	sbuf.endflag = 0x55aa;
	// pthread_mutex_lock(&file_mutex[chan_num]);
	//fwrite(&sbuf.save_data, 3*sizeof(UINT64)/*sizeof(NETFILE_RECD_INFO)*/, 1, output_file[chan_num]);
	msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

	//pthread_mutex_unlock(&file_mutex[chan_num]);


	//	sbuf.endflag = 1;
	//msgsnd(msgqid, &sbuf, sizeof(struct Hmsgbuf), 0);

	pthread_join(record_thread, NULL);

	#ifdef  FILE_FFWR
	 if(output_file[chan_num] != NULL)
    {printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
    	if(current_recd_info[chan_num].fileplback_flag == 0)//文件正在回放不关闭文件
    	{
	        // 关闭输出文件
	        fclose(output_file[chan_num]);
	        output_file[chan_num] = NULL;
    	}
        current_recd_info[chan_num].filesave_flag = 0; 
        fnum_offset = 0;
		rectimestamp_w = 0;
		rectimestamp_r = 1;
    }
#else
	if(file_fd[chan_num] != -1)
		{printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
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

#endif
	chaninfo[chan_num].rec_flag = 0;
    close(client_socket);
  


	

	free(ipinfo);
	
 
		
 
	 printf("1 handle_40G_netcmd_recode 1over,chan_num=%d\n",chan_num);
	free(arg);
    close(server_socket);
	chaninfo[chan_num].rec_flag = 0;
	 printf(" 1 handle_40G_netcmd_recode 2over,chan_num=%d\n",chan_num);

	// Delete_File();
	  pthread_exit(NULL);
}



void *handle_40G_netcmd_recode3(void *arg)
{
	char chan_num = *(char *)arg;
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
	int i =0;
	char filename[FILENAME_LENGTH];

	UINT64 revlen=0;
	UINT64 fileoffset = 0;
	void *addr=NULL;
	size_t map_size = 0;

	pthread_attr_t b; //线程属性
	pthread_attr_init(&b);  //初始化线程属性
	pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);	  //设置线程属性
	// struct Hmsgbuf sbuf;


/*	 key_t key;
    int msgqid;
	pthread_t record_thread;

    key = ftok(".", chan_num+1);
    msgqid = msgget(key, 0666 | IPC_CREAT);
    sbuf.mtype = 1;
	sbuf.endflag = 0;
   	 if (pthread_create(&record_thread, &b, Net_record_thread, arg) != 0) {
			perror("pthread_create");   
		}

	 printf("pthread_create1 key=%d \n",key); */  
	 
	/*
	  cpu_set_t mask;
	CPU_ZERO(&mask); // 清空CPU集合
	CPU_SET(chan_num, &mask); // 将CPU1添加到集合中

	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) != 0) {
	perror("pthread_setaffinity_np");
	}*/
	system(" sysctl -w kernel.msgmax=5242880");
	system("sysctl -w kernel.msgmnb=2000000000");
	int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        pthread_exit(NULL);
    }
	current_recd_info[chan_num].filesave_flag = 1;
    // 设置 SO_REUSEADDR 选项
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR|SO_REUSEPORT, &opt, sizeof(opt));
	int revbuf_size = NET_FRAME_MAX_LEN*4;
	socklen_t len = sizeof(revbuf_size);
	 setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
	 setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;

    server_addr.sin_port = htons(chaninfo[chan_num].port);//htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;//chaninfo[chan_num].ipaddr;//INADDR_ANY;//chaninfo[chan_num].ipaddr;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("recode-bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }

    printf("chan_num=%d,handle_40G_netcmd_recode Listening  (IP: %x) port 0x%x,revlen=%x,NET_FRAME_MAX_LEN=%x\n",chan_num, chaninfo[chan_num].ipaddr, chaninfo[chan_num].port,chaninfo[chan_num].reclength,NET_FRAME_MAX_LEN);
	 /*struct sockaddr_in client_addr;
	 socklen_t client_len = sizeof(client_addr);
	int client_socket=0;
	
    client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
    if (client_socket < 0) {
        perror("accept");
      //  continue;
      chaninfo[chan_num].rec_flag = 0;
    }*/
   
	pthread_t client_thread[5];
	int client_num = 0;
	int client_max = 0;
	

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);

	setsockopt(client_socket, SOL_SOCKET, SO_RCVBUF, &revbuf_size, sizeof(revbuf_size));
 	setsockopt(client_socket, SOL_SOCKET, SO_SNDBUF, &revbuf_size, sizeof(revbuf_size));
 
    if (client_socket < 0) {
        perror("accept");
       // continue;
    }

    // 创建线程处理客户端
    IP_INFO_s*  ipinfo = malloc(sizeof(IP_INFO_s));
   // int *client_fd = malloc(sizeof(int));
   // *client_fd = client_socket;
    ipinfo->socket_info = client_socket;
    
    ipinfo->ipaddr = server_addr.sin_addr.s_addr;
    ipinfo->port = client_addr.sin_port;
	ipinfo->chan_num = chan_num;
	chaninfo[chan_num].rec_flag = 1;
	time_diff mtext;
	 struct NRmsgbuf sbuf;
	key_t key;
	int msgqid;
	pthread_t record_thread;

	key = ftok(".", chan_num+10);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	msgctl(msgqid,IPC_RMID,NULL);
	msgqid = msgget(key, 0666 | IPC_CREAT);
	sbuf.mtype = 1;
	sbuf.endflag = 0;

	
	struct msqid_ds status;
	msgctl(msgqid,IPC_STAT,&status);
	while(status.msg_qnum>0)
	{
		msgrcv(msgqid, &sbuf, sizeof( struct NRmsgbuf), 0, 0);
		msgctl(msgqid,IPC_STAT,&status);
	}
	
	if (pthread_create(&record_thread, NULL, Net_record_thread, ipinfo) != 0) {
		  perror("pthread_create");   
	  }
	
	//msgctl(msgqid,IPC_STAT,&status);

	status.msg_qbytes = 2000000000;//924288000;
	msgctl(msgqid,IPC_SET,&status);
	msgctl(msgqid,IPC_STAT,&status);
	printf("Messages in queue:%ld\n",status.msg_qnum);
	printf("Bytes used:%lu\n",status.msg_cbytes);
	printf("Max bytes allowed:%lu\n",status.msg_qbytes);
	printf("--pthread_create1 key=%d,chan_num=%d \n",key,chan_num);

	  // 文件描述符集合
    fd_set read_fds;
    int max_fd;
	int activity;
	struct timeval timeout; // 超时设置
	// 设置超时时间
	timeout.tv_sec = 1;
	timeout.tv_usec = 0;//1000;//1ms
	/******test*********/
	time_t diff;
	float rate;
	char testtflag=0;
	printf("-------handle_40G_net_recode_client\n");
	char *ptr = NULL;
	//struct NRmsgbuf sbuf;
     while(chaninfo[chan_num].rec_flag)
    {

		 // 每次循环重新初始化文件描述符集合
        FD_ZERO(&read_fds);

        // 添加监听套接字到集合
        FD_SET(client_socket, &read_fds);
		max_fd = client_socket;

	
		  activity = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);

        if (activity < 0) {
            perror("Select error");
            break;
        }

        // 如果超时，继续等待
        if (activity == 0) {
			// printf("rec_flag=%d,chan_num=%d!\n",chaninfo[chan_num].rec_flag,chan_num);
            continue;
        }

		if(FD_ISSET(client_socket, &read_fds)) 
		 {
		 if(testtflag == 0)
		 	{
		 	time(&mtext.s_time);
			printf("test ---sbuf.mtext.s_time =%d\n",mtext.s_time);
			testtflag = 1;
		 	}
		 	
			if(ptr == NULL)
		 		{
				 #ifdef  FILE_FFWR
				 	ptr=malloc(NET_FRAME_MAX_LEN);
				 #else
				if(posix_memalign((void**)&ptr,4096,NET_FRAME_MAX_LEN))
				{
					printf("posix_memalign err\n");
				}
		 	#endif
				//ptr= NETPrecbuf[NETP_num][NETP_write[NETP_num]];
				//NETP_write[NETP_num]++;
				//if(NETP_write[NETP_num] >= NETPLMAX)
					//NETP_write[NETP_num]=0;
		 		}	
		 	ret =  read(client_socket, ptr+revlen, chaninfo[chan_num].reclength-revlen);
			
			  
			if(ret <= 0)
			{
				if(ptr!= NULL)
				free(ptr);
				ptr=NULL;
				break;
			}
			revlen += ret;
		//	printf("ret = %d,revlen=%x\n",ret,revlen);
			if(revlen < chaninfo[chan_num].reclength)
			{
				continue;
			}
			if(revlen != chaninfo[chan_num].reclength)
				printf("revlen==%x,chaninfo[chan_num].reclength=%x\n",revlen,chaninfo[chan_num].reclength);
			if(revlen < chaninfo[chan_num].reclength)
			{
				if(revlen > 4)
				{

				printf("revlen = %x,%x,%x,%x,%x\n",revlen,ptr[0],ptr[1],ptr[revlen-2],ptr[revlen-1]);
				   
					if((ptr[0] == 0xea)&&(ptr[1] == 0xea)&&(ptr[revlen-2] == 0x78)&&(ptr[revlen-1] == 0x56))
					{
						//full
					}
					else
					{
						continue;
					}
				}	
				
			}
			// bytes_received = recv(client_socket, (char*)&rev_cmd_req+tbytes_received, sizeof(RM_CMD_REQ_S)-tbytes_received, 0)
			
			 gettimeofday(&tv, NULL); // 获取当前时间
			timestamp = (tv.tv_sec*1000 + tv.tv_usec/1000);//转换成ms
			// 获取当前时间戳
			/*
			    struct timespec ts;
			    clock_gettime(CLOCK_MONOTONIC, &ts);
			    uint64_t timestamp = ts.tv_sec * 1000 + ts.tv_nsec / 1e6;*/
			    // 写入网络0通道文件

			sbuf.length = revlen;
			sbuf.timestamp = timestamp;
			sbuf.endflag = 0xaa55;
	   		sbuf.ptraddr = (UINT64)ptr;
			ptr=NULL;
	  		 #ifdef  FILE_FFWR
		   if(output_file[chan_num] == NULL)
		   	#else
			  if(file_fd[chan_num] == -1)
			#endif
	        {
	                // 打开输出文件
	            memset(filename,0,FILENAME_LENGTH);
					//if((chaninfo[chan_num].recd_chan_num == 8)||(chaninfo[chan_num].recd_chan_num==9)||(chaninfo[chan_num].recd_chan_num==10))
	          // sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,3, chaninfo[chan_num].ipaddr,timestamp);
				//	else
	            sprintf(filename, "/%s/%d/F%x_start_%lu",FISAVEDIR,chaninfo[chan_num].recd_chan_num,0/*chaninfo[chan_num].ipaddr*/,0/*timestamp*/);
				
				 //sprintf(filename, "/%s/F%x_start",FISAVEDIR,chaninfo[chan_num].recd_chan_num);
	          //  printf("1filename=%s\n",filename);
				 pthread_mutex_lock(&file_mutex[chan_num]);
				 #ifdef  FILE_FFWR
	            output_file[chan_num] = fopen(filename,"wb+");//"wb+" "rb+"
	            if (!output_file[chan_num]) {
					 pthread_mutex_unlock(&file_mutex[chan_num]);
	                perror("fopen");
	                exit(EXIT_FAILURE);
	            }
				#else
				file_fd[chan_num]=open(filename,O_RDWR | O_CREAT | O_DIRECT|O_TRUNC,0644);//O_DIRECT
				 
				#endif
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
				fileoffset = 0;
				file_len_num = 0;
				 printf("1filename=%s over\n",filename);
			//	printf("revlen = %x,%x,%x,%x,%x,%x,%x,%x,%x\n",revlen,save_data.recbuf[0],save_data.recbuf[1],save_data.recbuf[revlen-2],save_data.recbuf[revlen-1],
				//	save_data.recbuf[4],save_data.recbuf[5],save_data.recbuf[6],save_data.recbuf[7]);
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
	       	
		//printf("file_len_num=%x,fileoffset=%x\n",file_len_num,fileoffset);
			file_len_num += (revlen+3*sizeof(UINT64));

			boad_status.uiRecdPkgSize[chan_num] = file_len_num;

			fileoffset+= (revlen+3*sizeof(UINT64));//ce shi yong 
			

			if(fnum_offset >= 100)
			{
				//fnum_offset=0;
			}
			//sbuf.endflag = 0;
			sbuf.mtype = 1;
			msgctl(msgqid,IPC_STAT,&status);
		//	if(status.msg_qnum>(NETPLMAX-1))
			//	 printf("RECODE[%d] : msg_qnum=%d\n",chan_num,status.msg_qnum);
			while(status.msg_qnum>2000)//(NETPLMAX-1)
			{
				usleep(10);
				msgctl(msgqid,IPC_STAT,&status);
				if(chaninfo[chan_num].rec_flag== 0)
				{
					printf("Messages in queue:%ld\n",status.msg_qnum);
					break;
				}
			}
			for(i = 0; i < RM_MAX_CHAN_NUM; i++)
			{
				if((cur_back_info.rechan[i] == chan_num)&&(cur_back_info.fileplback_flag[i] == 1))
				{
					ret = send(sendsocket_info[i],(const void *)sbuf.ptraddr,NET_FRAME_MAX_LEN,0 );
					if (ret < 0)
					{
						cur_back_info.fileplback_flag[i] = 0;
						cur_back_info.rechan[i] = 0;
						printf("ret=%d\n",ret);
					}
				}
			}
				
			msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

			//刷新到硬盘
			// fflush(output_file[chan_num]);
			// fsync(fileno(output_file[chan_num]));

			// pthread_mutex_unlock(&file_mutex[chan_num]);
			// file_len_num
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
				printf("RECODE[%d] : %0.2f MB/s,msg_qnum=%d\n",chan_num,rate,status.msg_qnum);
				fileoffset=0;
			}

			revlen = 0;
		}
   }
	sbuf.length = 0;
	sbuf.timestamp = timestamp;
	sbuf.endflag = 0x55aa;
	// pthread_mutex_lock(&file_mutex[chan_num]);
	//fwrite(&sbuf.save_data, 3*sizeof(UINT64)/*sizeof(NETFILE_RECD_INFO)*/, 1, output_file[chan_num]);
	msgsnd(msgqid, &sbuf, sizeof(struct NRmsgbuf), 0);

	//pthread_mutex_unlock(&file_mutex[chan_num]);


	//	sbuf.endflag = 1;
	//msgsnd(msgqid, &sbuf, sizeof(struct Hmsgbuf), 0);

	pthread_join(record_thread, NULL);

	#ifdef  FILE_FFWR
	 if(output_file[chan_num] != NULL)
    {printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
    	if(current_recd_info[chan_num].fileplback_flag == 0)//文件正在回放不关闭文件
    	{
	        // 关闭输出文件
	        fclose(output_file[chan_num]);
	        output_file[chan_num] = NULL;
    	}
        current_recd_info[chan_num].filesave_flag = 0; 
        fnum_offset = 0;
		rectimestamp_w = 0;
		rectimestamp_r = 1;
    }
#else
	if(file_fd[chan_num] != -1)
		{printf("chan_num =%d,fileplback_flag=%d,sun_frame=%d\n",chan_num,current_recd_info[chan_num].fileplback_flag,current_recd_info[chan_num].sum_num_offset);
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

#endif
	chaninfo[chan_num].rec_flag = 0;
    close(client_socket);
  


	

	free(ipinfo);
	
 
		
 
	 printf("3handle_40G_netcmd_recode 1over,chan_num=%d\n",chan_num);
	free(arg);
    close(server_socket);
	chaninfo[chan_num].rec_flag = 0;
	 printf("3handle_40G_netcmd_recode 2over,chan_num=%d\n",chan_num);

	// Delete_File();
	  pthread_exit(NULL);
}





