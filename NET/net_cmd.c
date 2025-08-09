#include "../global.h"


void *listen_cmd_interface(void *arg);
void *listen_heart_interface(void *arg);
void *handle_cmd_client(void *arg);
int init_recode_chan();

int stop_back_info_num(UINT32        Port ,char mode)
{
	int i = 0;
	for(i = 0; i < RM_MAX_CHAN_NUM; i++)
	{
		if(mode == 0)
		{
			if(Port == cur_back_info.port[i])
			{
			printf("stop_back_info_num i=%d\n",i);
				if(cur_back_info.fileplback_flag[i] == 1)
				{
					cur_back_info.fileplback_flag[i] = 0;
					cur_back_info.port[i] = 0;
					cur_back_info.DstChan[i] = 0;
					cur_back_info.mode[i] = -1;
					cur_back_info.rechan[i] = -1;
					
				}
				//break;
			}
		}
		else
		{
			if(Port == cur_back_info.DstChan[i])
			{printf("Port=%d,cur_back_info.DstChan[%d]=%d\n",Port,i,cur_back_info.DstChan[i]);
				if(cur_back_info.fileplback_flag[i] == 1)
				{
					cur_back_info.fileplback_flag[i] = 0;
					cur_back_info.port[i] = 0;
					cur_back_info.DstChan[i] = 0;
					cur_back_info.mode[i] = -1;
					cur_back_info.rechan[i] = -1;
				}
				break;
			}
		}
		
		
	}

	return i;
}

// 获取接口的 IP 地址
int get_interface_ip(const char *ifname, char *ip_str) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return -1;

    struct ifreq ifr;
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    if (ioctl(fd, SIOCGIFADDR, &ifr) < 0) {
        close(fd);
        return -1;
    }

    struct sockaddr_in *ip = (struct sockaddr_in *)&ifr.ifr_addr;
    strcpy(ip_str, inet_ntoa(ip->sin_addr));
    close(fd);
    return 0;
}
int is_directory_exists(const char *path) {
	struct stat path_stat;
	if (stat(path, &path_stat) != 0) {
		if (mkdir(path, 0777) != 0 && errno != EEXIST)   //不存则创建目录
		{
            perror("mkdir");
            
            return -1;
    	}
		return 0; // 
	}
	return S_ISDIR(path_stat.st_mode); // 是否为目录
}


int init_recode_chan()
{
	int i = 0;
	 char if_ip[INET_ADDRSTRLEN];
	 char buf[80];

	// chaninfo[0].uiSrioID = 0x01;
	chaninfo[0].recd_chan_num = 0;//0和1 通道信息对应 SRIO通道
	chaninfo[0].rec_flag = 0;
	chaninfo[0].reclength = SRIO_FRAME_MAX_LEN;//4M
	//chaninfo[1].uiSrioID = 0x02;
	chaninfo[1].recd_chan_num = 1;
	chaninfo[1].rec_flag = 0;
	chaninfo[2].reclength = SRIO_FRAME_MAX_LEN;//4M
	sprintf(buf,"%s/0",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/1",FISAVEDIR);
	is_directory_exists(buf);
	
	for(i = 2; i<8; i++)
	{
		if (get_interface_ip(interfaces[i-2], if_ip) < 0) {
	      
	        printf("ip addr is not exit!\n");
	    }
		else
		{
			if(i==3)
			{
				chaninfo[i].ipaddr = inet_addr(if_ip);
				printf("ipaddr=%x,chan = %d\n",chaninfo[i].ipaddr,i);
				
				chaninfo[i].recd_chan_num = i;


				chaninfo[8].ipaddr = inet_addr(if_ip);
				printf("ipaddr=%x,chan = %d\n",chaninfo[8].ipaddr,8);
				chaninfo[8].recd_chan_num = 8;
				chaninfo[8].rec_flag = 0;
				chaninfo[8].reclength = NET_FRAME_MAX_LEN;//32k
		
				memset(buf,0,80);
				sprintf(buf,"%s/%d",FISAVEDIR,8);
				is_directory_exists(buf);
	
				chaninfo[9].ipaddr = inet_addr(if_ip);
				printf("ipaddr=%x,chan = %d\n",chaninfo[9].ipaddr,9);
				chaninfo[9].recd_chan_num = 9;
				chaninfo[9].rec_flag = 0;
				chaninfo[9].reclength = NET_FRAME_MAX_LEN;//32k

				memset(buf,0,80);
				sprintf(buf,"%s/%d",FISAVEDIR,9);
				is_directory_exists(buf);

				chaninfo[10].ipaddr = inet_addr(if_ip);
				printf("ipaddr=%x,chan = %d\n",chaninfo[10].ipaddr,10);
				chaninfo[10].recd_chan_num = 10;
				chaninfo[10].rec_flag = 0;
				chaninfo[10].reclength = NET_FRAME_MAX_LEN;//32k

				memset(buf,0,80);
				sprintf(buf,"%s/%d",FISAVEDIR,10);
				is_directory_exists(buf);
			}
			else
			{
				chaninfo[i].ipaddr = inet_addr(if_ip);
				printf("ipaddr=%x,chan = %d\n",chaninfo[i].ipaddr,i);
				
				chaninfo[i].recd_chan_num = i;
			}
		}
		chaninfo[i].rec_flag = 0;
		chaninfo[i].reclength = NET_FRAME_MAX_LEN;//32k

		memset(buf,0,80);
		sprintf(buf,"%s/%d",FISAVEDIR,i);
	is_directory_exists(buf);
	}

/*
for(i = 0; i<10; i++)
{
	  memset(buf,0,80);

	  sprintf(buf, "fallocate -l 200G /%s/F%x_start",FISAVEDIR,i);
	  system(buf);
}*/
	
	/*sprintf(buf,"%s/0",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/1",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/2",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/3",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/4",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/5",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/6",FISAVEDIR);
	is_directory_exists(buf);
	sprintf(buf,"%s/7",FISAVEDIR);
	is_directory_exists(buf);*/
}



/****获取空的回放的结构体信息******/
int get_back_info_num(UINT32        Port,char mode)
{
	int i = 0;
	for(i = 0; i < RM_MAX_CHAN_NUM; i++)
	{
		if(mode == 0)//网络回放根据端口号判断当前端口号是否有回放
		{
			if(Port == cur_back_info.port[i])
			{
				if(cur_back_info.fileplback_flag[i] == 1)
				{
					return -1;
				}
			}
		}
		else//SRIO回放根据目的ID，判断当前是否有回放
		{
			if(Port == cur_back_info.DstChan[i])
			{
				if(cur_back_info.fileplback_flag[i] == 1)
				{
					return -1;
				}
			}
		}
		
	}
	for(i = 0; i < RM_MAX_CHAN_NUM; i++)
	{
		printf("cur_back_info.fileplback_flag[%d]=%d\n",i,cur_back_info.fileplback_flag[i]);
		if(cur_back_info.fileplback_flag[i] == 0)
		{
			return i;
		}
	}

	return -1;
}

int get_recode_chan(char mode, CHAN_INFO_S *ppdata)
{
    int i = 0;
	int bondchan = 0;
    if(mode == 0)
    {
        for(i = 0; i < RM_MAX_CHAN_NUM; i++)
        {
            if((chaninfo[i].ipaddr == ppdata->ipaddr))//&&
            {
            	if(i == 3)
            	{
					if(chaninfo[i].rec_flag == 0)
					{
						bondchan = 3;	
					}
					else if(chaninfo[8].rec_flag == 0)
					{
						bondchan = 8;	
					}
					else if(chaninfo[9].rec_flag == 0)
					{
						bondchan = 9;	
					}
					else if(chaninfo[10].rec_flag == 0)
					{
						bondchan = 10;	
					}
					ppdata->recd_chan_num = chaninfo[bondchan].recd_chan_num;
		            return chaninfo[bondchan].recd_chan_num;
				}
				else
				{
	            	ppdata->recd_chan_num = chaninfo[i].recd_chan_num;
		            return chaninfo[i].recd_chan_num;
				}
				
            }
        }
    }
	else if(mode == 2)
    {
        for(i = 0; i < RM_MAX_CHAN_NUM; i++)
        {
            if((chaninfo[i].ipaddr == ppdata->ipaddr))//&&
            {
            	if(i == 3)
            	{
					if((chaninfo[i].rec_flag == 1)&&(chaninfo[i].port == ppdata->port))
					{
						bondchan = 3;	
					}
					else if((chaninfo[8].rec_flag == 1)&&(chaninfo[8].port == ppdata->port))
					{
						bondchan = 8;	
					}
					else if((chaninfo[9].rec_flag == 1)&&(chaninfo[8].port == ppdata->port))
					{
						bondchan = 9;	
					}
					ppdata->recd_chan_num = chaninfo[bondchan].recd_chan_num;
		            return chaninfo[bondchan].recd_chan_num;
				}
				else
				{
	            	ppdata->recd_chan_num = chaninfo[i].recd_chan_num;
		            return chaninfo[i].recd_chan_num;
				}
				
            }
        }
    }
    else if(mode == 1)
    {
        for(i = 0; i < RM_MAX_CHAN_NUM; i++)
        {
            if(chaninfo[i].uiSrioID == ppdata->uiSrioID)
            {
                ppdata->recd_chan_num = chaninfo[i].recd_chan_num;
                return chaninfo[i].recd_chan_num;
            }
        }
    }
	else if(mode == 3)
    {
        for(i = 0; i < RM_MAX_CHAN_NUM; i++)
        {
            if((chaninfo[i].ipaddr == ppdata->ipaddr))//&&
            {
            	
	            	ppdata->recd_chan_num = chaninfo[i].recd_chan_num;
		            return chaninfo[i].recd_chan_num;
				
				
            }
        }
    }
	
	return -1;
}




//心跳发送
void *handle_heart_client(void *arg) 
{
    
    RM_CMD_REQ_S cmd;
    RM_RECD_CMD_S data;
     IP_INFO_s client_socket ;
	 RM_PBACK_CMD_S data1;

	 struct statfs diskInfo;
	unsigned long long freespace = 0;
	unsigned long long totalBlocks = 0;
	unsigned long long freeDisk = 0;
	
	
     memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));
     memset(&cmd,0,sizeof(RM_CMD_REQ_S));
     memset(&data,0,sizeof(RM_RECD_CMD_S));


     cmd.uiHead = HEAD;
     cmd.uiEnd = TAIL;
     cmd.uiLen = sizeof(RM_CMD_REQ_S);
    // cmd.uiCmdID = RM_MODULESTATUS;/*心跳*/
     cmd.uiCmdID = RM_MODULESTATUS;//RM_FLPBACK;//RM_FLRECORD;//RM_MODULESTATUS;/*心跳*/
     data.uiCmdRecdCmd = RM_START_RECORD;//RM_START_RECORD;//;//RM_START_RECORD;
	 data.uiLinkType = RAPIDIO_TYPE;//UDP_TYPE;//UDP_TYPE;//TCP_TYPE;
	 data.uiCmdChan = 0;
	 data.srioOffset = 0x20000000;
	 data.netSrcInfo.ipaddr = 0x7805a8c0; //192.168.5.120
	 data.netSrcInfo.port = 0x9001; 
	 data.sRecdDspInfo.boxId = 0;
	 data.sRecdDspInfo.coreId = 0;
	 data.sRecdDspInfo.dbinfo = 0;
	 data.sRecdDspInfo.dspId = 0;
	 data.sRecdDspInfo.slotId = 0;
	 data.sRecdDspInfo.srioId = 0x55;
	 memcpy(cmd.pData,&data,RM_FIX_PDATA_LEN);

	/* data1.uiCmdPbackCmd = RM_START_PBACK;
	 
    data1.uiLinkType = TCP_TYPE;
	data1.netSrcInfo.ipaddr = 0x7805a8c0; //192.168.5.120
	 data1.netSrcInfo.port = 0x9001; 
	 data1.uiPbackMode = FULL_SPEED;//ORIGIN
	data1.uiPBackFrameCount = 0;
	  memcpy(cmd.pData,&data1,RM_FIX_PDATA_LEN);*/
     int ret = 0;

	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.srioId = 0;
	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.boxId = 0;
	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.coreId = 0;
	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.dbinfo = 0;
	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.dspId = 0;
	boad_status.sRecdPkgNumInfo[0].DspRecdNodeInfo.slotId = 0;
	boad_status.sRecdPkgNumInfo[0].ullRecdPkgNum = 0; 
     while ((!rcv_exit[0])) {
      
      /*if(send(client_socket.socket_info,&cmd,sizeof(RM_CMD_REQ_S),0)<0)
       {
            perror("handle_heart_client send err!\n");
            break;
       }*/
      ret = send(client_socket.socket_info,&cmd,sizeof(RM_CMD_REQ_S), 0);
       if (ret < 0) {
           if (errno == EPIPE || errno == ECONNRESET) {
               printf("Client heat disconnected\n");
              // close(client_socket.socket_info);
             //  return;
             break;
           } else {
               perror("send heat error");
              // close(client_socket.socket_info);
               //return;
               break;
           }
       }

		statfs(FISAVEDIR, &diskInfo);//可以sfs.f_blocks/1024×f_bsize/1024=MB单位）
		totalBlocks = diskInfo.f_bsize;
		freeDisk = diskInfo.f_bfree * totalBlocks;
		boad_status.uiAllSize = (diskInfo.f_blocks/1024*diskInfo.f_bsize/1024/1024);
		boad_status.uiRemainedSize = freeDisk/1024/1024/1024;
	
       sleep(5);
      
     }
 
     
     close(client_socket.socket_info);
     free(arg);
     pthread_exit(NULL);
 }
 



// 处理指令消息客户端连接
void *handle_cmd_client(void *arg) {
   // int client_socket = *(int *)arg;
    IP_INFO_s client_socket ;
    RM_CMD_REQ_S rev_cmd_req;
	
   // DspNodeInfoT   srio_info;//srio 收发的时候填写到应答帧
    NetNodeInfo   netipport;//网络 收发的时候填写到应答帧
    CHAN_INFO_S chandata;
    char chan_num = 0;
   // RM_RECD_CMD_S rev_recd_cmd;
    UINT64		fnum_offset = 0;
    UINT64     timestamp = 0;
	
	UINT64     rectimestamp[255] = {0};//记录当前时间前100ms时间  100个环形数组
	UINT64	   recfnum_offset[255] = {0};
	int rectimestamp_w = 0;//记录当前时间前100ms时间 存的数据位置
	int rectimestamp_r = 0;//记录当前时间前100ms时间 读的数据位置
    struct timeval tv;
    FILE_SAVE_INFO save_data;
    char filename[FILENAME_LENGTH];
    RM_PBACK_CMD_S flpback_data;
	char if_ip[INET_ADDRSTRLEN];
    memcpy(&client_socket,(IP_INFO_s *)arg,sizeof(IP_INFO_s));
    
   // char buffer[MAX_PACKET_SIZE];
    ssize_t bytes_received = 0,tbytes_received = 0;

    pthread_attr_t b; //线程属性
    pthread_attr_init(&b);  //初始化线程属性
    pthread_attr_setdetachstate(&b, PTHREAD_CREATE_DETACHED);      //设置线程属性


 
    while ((bytes_received = recv(client_socket.socket_info, (char*)&rev_cmd_req+tbytes_received, sizeof(RM_CMD_REQ_S)-tbytes_received, 0)) > 0) {
     
        tbytes_received += bytes_received;
	//	printf("rev tbytes_received=%d\n",tbytes_received);fflush(stdout);
		if(tbytes_received >= 4)
		{
			if(rev_cmd_req.uiHead != HEAD)
			{
				tbytes_received = 0;
			}
			
		}
	//	printf("rev 1 tbytes_received=%d\n",tbytes_received);fflush(stdout);
        if( tbytes_received >= sizeof(RM_CMD_REQ_S))    
        {
            if((rev_cmd_req.uiHead == HEAD)&&(rev_cmd_req.uiEnd == TAIL))
            {
            	memset(&chandata,0,sizeof(CHAN_INFO_S));
            	pthread_mutex_lock(&handle_cmd_client_mutex);
                if(rev_cmd_req.uiCmdID == RM_FLRECORD)/*记录命令*/
                { 
                    memcpy(&save_data.recdata,rev_cmd_req.pData,RM_FIX_PDATA_LEN);
					 printf("rec---uiCmdRecdCmd = %d(1 start 4 stop)****uiLinkType=%d,uiCmdRecdCmd=%d!\n",save_data.recdata.uiCmdRecdCmd,save_data.recdata.uiLinkType,save_data.recdata.uiCmdRecdCmd);
                  //	if(save_data.recdata.uiCmdRecdCmd == RM_START_RECORD)/*记录启动*/
                  	{
						if(save_data.recdata.uiLinkType == RAPIDIO_TYPE)
						{
							if(save_data.recdata.uiCmdRecdCmd == RM_START_RECORD)
							{
								chan_num = save_data.recdata.uiCmdChan-1;
								printf("0save_data.recdata.uiCmdChan=%d,uiCrc=%d\n",save_data.recdata.uiCmdChan,rev_cmd_req.uiCrc);
								if(save_data.recdata.uiCmdChan <= 2)//SRIO 只有两个通道0 和 1
								{
									if(sriommpinfo[chan_num].rec_flag == 0)//判断当前通道是否记录
									{
										sriommpinfo[chan_num].rio_base = save_data.recdata.srioOffset;
										sriommpinfo[chan_num].srioId = save_data.recdata.sRecdDspInfo.srioId;//slotId;							
									//	sriommpinfo[chan_num].ob_size = save_data.recdata.uiRecdPkgSize;
										//do_ibwin_mmp(&sriommpinfo[save_data.recdata.uiCmdChan]);
										sriommpinfo[chan_num].rec_flag = 1;

										chaninfo[chan_num].rec_flag = 1;

										boad_status.uiRecdPkgSize[chan_num] = 0;
										
									//	int ret = rio_dbrange_enable(sriommpinfo[save_data.recdata.uiCmdChan].sriofd, sriommpinfo[save_data.recdata.uiCmdChan].srioId, 0x0000, 0xffff);
									//	if (ret) {
									//		printf("Failed to enable DB range, err=%d\n", ret);
											
									//	}
										printf("1save_data.recdata.uiCmdChan=%d\n",save_data.recdata.uiCmdChan);
										 pthread_t client_thread;
										char *pchan_num = malloc(sizeof(char));
										*pchan_num = chan_num;
										// pthread_attr_setstacksize(&b, 24*1024*1024);      //设置线程属性
								        if (pthread_create(&client_thread, &b, handle_recode_SRIO_sev, pchan_num) != 0) {
								            perror("pthread_create");
								           
								        }
										
									}
								}
								
							}
							else if(save_data.recdata.uiCmdRecdCmd == RM_STOP_RECORD)//
							{
							printf("save_data.recdata.uiCmdChan =%d\n",save_data.recdata.uiCmdChan);
								if(save_data.recdata.uiCmdChan <= 2)//SRIO 只有两个通道0 和 1
								{	
									if(sriommpinfo[save_data.recdata.uiCmdChan-1].rec_flag == 1)//判断当前通道是否记录
									{
										sriommpinfo[save_data.recdata.uiCmdChan-1].rio_base = save_data.recdata.srioOffset;
										sriommpinfo[save_data.recdata.uiCmdChan-1].srioId = save_data.recdata.sRecdDspInfo.srioId;
										//do_ibwin_unmmp(&sriommpinfo[save_data.recdata.uiCmdChan]);
										sriommpinfo[save_data.recdata.uiCmdChan-1].rec_flag = 0;
										chaninfo[save_data.recdata.uiCmdChan-1].rec_flag = 0;
										sem_post(&SRIOrec_semid[save_data.recdata.uiCmdChan-1]);
										//int ret =  rio_dbrange_disable(sriommpinfo[save_data.recdata.uiCmdChan].sriofd, sriommpinfo[save_data.recdata.uiCmdChan].srioId, 0x0000, 0xffff);
									//	if (ret) {
									//		printf("Failed to  rio_dbrange_disable DB range, err=%d\n", ret);
											
									//	}
										
									}
								}
							}
								
							//save_data.recdata.sRecdDspInfo.srioId
						}
						else if((save_data.recdata.uiLinkType == TCP_TYPE)||(save_data.recdata.uiLinkType == UDP_TYPE))
						{
							if(save_data.recdata.uiCmdRecdCmd == RM_START_RECORD)//开启TCP服务器记录数据
							{
							printf("**************save_data.recdata.uiCmdChan=%d,uiCrc=%d\n",save_data.recdata.uiCmdChan,rev_cmd_req.uiCrc);
							if(save_data.recdata.uiCmdChan == 3)
							{
								if (get_interface_ip(interfaces[2], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
										
							}
							else if(save_data.recdata.uiCmdChan == 4)
							{
									if (get_interface_ip(interfaces[3], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
							else if(save_data.recdata.uiCmdChan == 6)
							{
									if (get_interface_ip(interfaces[1], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
								//chandata.ipaddr = save_data.recdata.netSrcInfo.ipaddr;
								chandata.port = save_data.recdata.netSrcInfo.port;
								chan_num = get_recode_chan(0,&chandata);
								//chaninfo[chan_num].reclength = save_data.recdata.uiRecdPkgSize;
								chaninfo[chan_num].port = save_data.recdata.netSrcInfo.port;

								boad_status.uiRecdPkgSize[chan_num] = 0;
								
								 pthread_t client_thread;
								 if(chaninfo[chan_num].rec_flag == 0)
								 {
								 	char *pchan_num = malloc(sizeof(char));
									*pchan_num = chan_num;
									printf("handle_recode_tcp_sev chan_num=%d\n",*pchan_num);//
									if(chan_num == 3)
									{
									
											if (pthread_create(&client_thread, &b, handle_40G_netcmd_recode, pchan_num) != 0) {
									            perror("pthread_create");
									           
									        }

											char *pchan_num1 = malloc(sizeof(char));
											*pchan_num1 = 8;
											chaninfo[*pchan_num1].port = save_data.recdata.netSrcInfo.port+1;

										boad_status.uiRecdPkgSize[*pchan_num1] = 0;
											pthread_t client_thread1;
											if (pthread_create(&client_thread1, &b, handle_40G_netcmd_recode3, pchan_num1) != 0) {
									            perror("pthread_create");
									           
									        }
										/*	usleep(1000000);
											client_40G_num =2;
											pthread_t client_thread2;
											if (pthread_create(&client_thread2, &b, handle_40G_netcmd_recode, pchan_num) != 0) {
									            perror("pthread_create");
									           
									        }*/
									}
									else
										{//handle_recode_tcp_sev
										
									        if (pthread_create(&client_thread, &b, handle_40G_netcmd_recode, pchan_num) != 0) {
									            perror("pthread_create");
									           
									        }
										}
									chaninfo[chan_num].rec_flag = 1;
									chandata.rec_flag = 1;
								 }
								
							}
							else if(save_data.recdata.uiCmdRecdCmd == RM_STOP_RECORD)//停止TCP服务器记录数据
							{
								if(save_data.recdata.uiCmdChan == 3)
								{
									if (get_interface_ip(interfaces[2], if_ip) < 0) {
								      
								        printf("ip addr is not exit!\n");
								    }
									
									chandata.ipaddr = inet_addr(if_ip);
											
								}
								else if(save_data.recdata.uiCmdChan == 4)
								{
										if (get_interface_ip(interfaces[3], if_ip) < 0) {
								      
								        printf("ip addr is not exit!\n");
								    }
									
									chandata.ipaddr = inet_addr(if_ip);
								}
								else if(save_data.recdata.uiCmdChan == 6)
								{
										if (get_interface_ip(interfaces[1], if_ip) < 0) {
								      
								        printf("ip addr is not exit!\n");
								    }
									
									chandata.ipaddr = inet_addr(if_ip);
								}
								//chandata.ipaddr = save_data.recdata.netSrcInfo.ipaddr;
								chandata.port = save_data.recdata.netSrcInfo.port;
								chan_num = get_recode_chan(2,&chandata);
								chaninfo[chan_num].rec_flag = 0;
								chaninfo[chan_num].port = 0;
								chandata.rec_flag = 0;
								 printf("RM_STOP_RECORD  rec_flag=%d,chan_num=%d,IPADDR=%d\n",chaninfo[chan_num].rec_flag,chan_num,save_data.recdata.netSrcInfo.ipaddr);
							}
						}
						
					}
                   
					save_data.recdata.sRecdDspInfo.boxId =1;
				 	save_data.recdata.sRecdDspInfo.slotId = 1;
					save_data.recdata.sRecdDspInfo.dbinfo=1;
					save_data.recdata.sRecdDspInfo.dspId=1;
					save_data.recdata.sRecdDspInfo.slotId=1;
					save_data.recdata.sRecdDspInfo.srioId=chaninfo[chan_num].uiSrioID;
                  //  save_data.recdata.netSrcInfo.ipaddr=client_socket.ipaddr;
	             //   save_data.recdata.netSrcInfo.port=client_socket.port;
	             //   memcpy(rev_cmd_req.pData,&save_data.recdata,RM_FIX_PDATA_LEN);
	               
	                if(send(client_socket.socket_info,&rev_cmd_req, sizeof(RM_CMD_REQ_S),0)<0)
	                {
	                        printf("handle_heart_client send err!\n");      
	                }
                    
                }
                else  if(rev_cmd_req.uiCmdID == RM_FLPBACK)/*回放命令*/
                {
                	
                    memcpy(&flpback_data,rev_cmd_req.pData,RM_FIX_PDATA_LEN);
					// printf("#rec#--flpback_data.uiSrcChan=%d-uiCmdPbackCmd  = %d-uiLinkType=%d,uiPbackMode=%d!\n",flpback_data.uiSrcChan,flpback_data.uiCmdPbackCmd ,flpback_data.uiLinkType,flpback_data.uiPbackMode);
                 
                    if(flpback_data.uiCmdPbackCmd == RM_START_PBACK)/*回放启动*/
                    {
                   // printf("RM_START_PBACK flpback_info->uiSrcChan=%d,flpback_info->uiDstChan=%d,srioId=%d\n", flpback_data.uiSrcChan,flpback_data.uiDstChan,flpback_data.sPbackDspInfo.srioId);
							
                        //判断回放的记录通道
                        //先判断回放的方式uiLinkType   是网络  还是 srio，如果是网络获取节点信息ip和端口  如果是srio 获取节点信息的ID
                        if(flpback_data.uiLinkType == RAPIDIO_TYPE)
                        {
                       		 chandata.uiSrioID =  chaninfo[flpback_data.uiSrcChan-1].uiSrioID;
							chandata.recd_chan_num=flpback_data.uiSrcChan-1;
                          	int ret = flpback_data.uiSrcChan-1; //get_recode_chan(1,&chandata);
                         	int backnum = get_back_info_num(flpback_data.uiDstChan,1); 
							printf("-RM_START_PBACK-ret=%d,backnum=%d\n",ret,backnum);
							 printf("RM_START_PBACK srioOffset =%x,flpback_info->uiSrcChan=%d,flpback_info->uiDstChan=%d,srioId=%d\n", flpback_data.srioOffset,flpback_data.uiSrcChan,flpback_data.uiDstChan,flpback_data.sPbackDspInfo.srioId);
									
							if((ret >= 0)&&(backnum>=0))
							{
								if(cur_back_info.fileplback_flag[backnum] == 0)
	                        	{
	                         		current_recd_info[chandata.recd_chan_num].fileplback_flag ++;  //当前是否正在回放 1 正在回放 0 停止回放 
									
									cur_back_info.fileplback_flag[backnum] = 1;
									cur_back_info.ipaddr[backnum] = chandata.ipaddr;
									cur_back_info.port[backnum] = chandata.port;
									cur_back_info.DstChan[backnum] = flpback_data.uiDstChan;
									cur_back_info.rechan[backnum] = flpback_data.uiSrcChan-1;
									cur_back_info.mode[backnum] = 0;
									cur_back_info.srioOffset[backnum] = flpback_data.srioOffset;  
									memcpy(&cur_back_info.sPbackDspInfo[backnum],&flpback_data.sPbackDspInfo,sizeof(DspNodeInfoT));	
									
										NETSRIOTH_PBACK *flpback_info = malloc(sizeof(NETSRIOTH_PBACK));
		                            	flpback_info->uiCmdPbackCmd = flpback_data.uiCmdPbackCmd;			//start，stop
									    flpback_info->uiSrcChan = flpback_data.uiSrcChan-1;			//单记录回放两路修订通道，数据源通道
									    flpback_info->uiDstChan = flpback_data.uiDstChan-1;			//回放目标通道			
									   //flpback_info->uiCmdPbackFileName[RM_FLNAME_LENGTH];
									    flpback_info->uiPbackMode = flpback_data.uiPbackMode;				//全速 、 原样 	
										memcpy(&flpback_info->sPbackDspInfo,&flpback_data.sPbackDspInfo,sizeof(DspNodeInfoT));			/*回放节点信息，要回放到的位置*/
									   // flpback_info->uiPlayAddr = flpback_data.uiPlayAddr;				//DSP（或CPU）回放数据基地址。
									    flpback_info->uiPbackTimeOffset = flpback_data.uiPbackTimeOffset;   	//如果回访的文件已经停止记录，此offset表示 lasttime 回退100ms数 。如果回访的文件正在记录 ，表示在当前时间 回退 100ms的数量。
										flpback_info->uiLinkType = flpback_data.uiLinkType;				/*回放链路类型*/
									    flpback_info->uiPbackExpectedTick = flpback_data.uiPbackExpectedTick;		/*回放节拍，用于回放端节拍验证*/
										flpback_info->uiPBackFrameCount = flpback_data.uiPBackFrameCount;       //回放多少帧 就 自动停止 ，0表示不自动停止 	
									    flpback_info->srioOffset = flpback_data.srioOffset;             //srio addr
									    memcpy(&flpback_info->netSrcInfo,&flpback_data.netSrcInfo,sizeof(NetNodeInfo));
										flpback_info->recd_chan_num = chandata.recd_chan_num;//从哪个记录通道拿数据回放
										flpback_info->pback_flag = backnum;

										boad_status.uiPbackPkgSize[backnum] = 0;
										
									//	int ret = rio_dbrange_enable(sriommpinfo[flpback_data.uiDstChan].sriofd,flpback_data.sPbackDspInfo.srioId , 0x0000, 0xffff);
										//	if (ret) {
									//			printf("Failed to enable DB range, err=%d\n", ret);
												
										//	}

										
									
									if(sriommpinfo[chan_num].rec_flag == 0)
									{
									#if 1
									pthread_t client_thread;
			                        if (pthread_create(&client_thread, &b, handle_pback_SRIO_sev, flpback_info) != 0) {
			                            perror("pthread_create");
			                            
			                        	}
										#endif
									
									}
									else
									{
										replay_flag[flpback_info->uiSrcChan] = 0xaa;
										printf("RM_START_PBACK replay_flag[%d]=%x\n",flpback_info->uiSrcChan,replay_flag[flpback_info->uiSrcChan]);
										pthread_t client_thread;
					                        if (pthread_create(&client_thread, &b, SRIO_send1, flpback_info) != 0) {
					                            perror("pthread_create");
					                            
					                        }
									}
	                        	}
							}
                          


                        }
                        else if((flpback_data.uiLinkType == TCP_TYPE)||(flpback_data.uiLinkType == UDP_TYPE))
                        {
                      //  printf(" flpback_info->uiSrcChan=%d,flpback_info->uiDstChan=%d,srioId=%d\n", flpback_data.uiSrcChan,flpback_data.uiDstChan,flpback_data.sPbackDspInfo.srioId);
				
							if(flpback_data.uiSrcChan == 3)
							{
								if (get_interface_ip(interfaces[2], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
										
							}
							else if(flpback_data.uiSrcChan == 4)
							{
									if (get_interface_ip(interfaces[3], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
							else if(flpback_data.uiSrcChan == 6)
							{
									if (get_interface_ip(interfaces[1], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
                        	//chandata.ipaddr = flpback_data.netSrcInfo.ipaddr;
							chandata.port = flpback_data.netSrcInfo.port;
                            int ret = get_recode_chan(3,&chandata);
							int backnum = get_back_info_num(chandata.port,0);
						//	printf("(((pbackTCP_TYPE src ip =%x,dst port=%d,ret=%d,backnum=%d\n",chandata.ipaddr,chandata.port,ret,backnum);
							
							if((ret >= 0)&&(backnum>=0))
							{
								
								
	                        	if(cur_back_info.fileplback_flag[backnum] == 0)
	                        	{
	                         		current_recd_info[chandata.recd_chan_num].fileplback_flag ++;  //当前是否正在回放 1 正在回放 0 停止回放 
									
									cur_back_info.fileplback_flag[backnum] = 0;
									cur_back_info.ipaddr[backnum] = chandata.ipaddr;
									//printf("**backnum=%d,ipaddr=%x,%x\n",backnum,cur_back_info.ipaddr[backnum],chandata.ipaddr);
									cur_back_info.port[backnum] = chandata.port;
									cur_back_info.mode[backnum] = 1;
									//cur_back_info.fileplback_flag[backnum] = 1;
									cur_back_info.DstChan[backnum] = flpback_data.uiDstChan;
								//	printf("****cur_back_info.DstChan[backnum]=%d******\n",cur_back_info.DstChan[backnum]);
									NETSRIOTH_PBACK *flpback_info = malloc(sizeof(NETSRIOTH_PBACK));
	                            	flpback_info->uiCmdPbackCmd = flpback_data.uiCmdPbackCmd;			//start，stop
								    flpback_info->uiSrcChan = flpback_data.uiSrcChan;			//单记录回放两路修订通道，数据源通道
								    flpback_info->uiDstChan = flpback_data.uiDstChan;			//回放目标通道					
									//flpback_info->uiCmdPbackFileName[RM_FLNAME_LENGTH];
								    flpback_info->uiPbackMode = flpback_data.uiPbackMode;				//全速 、 原样 	
									memcpy(&flpback_info->sPbackDspInfo,&flpback_data.sPbackDspInfo,sizeof(DspNodeInfoT));			/*回放节点信息，要回放到的位置*/
								  //  flpback_info->uiPlayAddr = flpback_data.uiPlayAddr;				//DSP（或CPU）回放数据基地址。
								    flpback_info->uiPbackTimeOffset = flpback_data.uiPbackTimeOffset;   	//如果回访的文件已经停止记录，此offset表示 lasttime 回退100ms数 。如果回访的文件正在记录 ，表示在当前时间 回退 100ms的数量。
									flpback_info->uiLinkType = flpback_data.uiLinkType;				/*回放链路类型*/
								    flpback_info->uiPbackExpectedTick = flpback_data.uiPbackExpectedTick;		/*回放节拍，用于回放端节拍验证*/
									flpback_info->uiPBackFrameCount = flpback_data.uiPBackFrameCount;       //回放多少帧 就 自动停止 ，0表示不自动停止 	
								    flpback_info->srioOffset = flpback_data.srioOffset;             //srio addr
								    memcpy(&flpback_info->netSrcInfo,&flpback_data.netSrcInfo,sizeof(NetNodeInfo));
									flpback_info->recd_chan_num = chandata.recd_chan_num;//从哪个记录通道拿数据回放
									flpback_info->pback_flag = backnum;
									
									boad_status.uiPbackPkgSize[backnum] = 0;
									pthread_t client_thread;
									if(chandata.recd_chan_num == 3)
									{

										current_recd_info[8].fileplback_flag ++;  //当前是否正在回放 1 正在回放 0 停止回放 
										
										cur_back_info.fileplback_flag[8] = 0;
										cur_back_info.ipaddr[8] = chandata.ipaddr;
										//printf("**backnum=%d,ipaddr=%x,%x\n",backnum,cur_back_info.ipaddr[backnum],chandata.ipaddr);
										cur_back_info.port[8] = chandata.port+1;
										cur_back_info.mode[8] = 1;
										//cur_back_info.fileplback_flag[backnum] = 1;
										cur_back_info.DstChan[8] = flpback_data.uiDstChan;
										printf("****cur_back_info.DstChan[backnum]=%d******\n",cur_back_info.DstChan[8]);
										NETSRIOTH_PBACK *flpback_info1 = malloc(sizeof(NETSRIOTH_PBACK));
		                            	flpback_info1->uiCmdPbackCmd = flpback_data.uiCmdPbackCmd;			//start，stop
									    flpback_info1->uiSrcChan = flpback_data.uiSrcChan;			//单记录回放两路修订通道，数据源通道
									    flpback_info1->uiDstChan = flpback_data.uiDstChan;			//回放目标通道					
										//flpback_info1->uiCmdPbackFileName[RM_FLNAME_LENGTH];
									    flpback_info1->uiPbackMode = flpback_data.uiPbackMode;				//全速 、 原样 	
										memcpy(&flpback_info1->sPbackDspInfo,&flpback_data.sPbackDspInfo,sizeof(DspNodeInfoT));			/*回放节点信息，要回放到的位置*/
									  //  flpback_info->uiPlayAddr = flpback_data.uiPlayAddr;				//DSP（或CPU）回放数据基地址。
									    flpback_info1->uiPbackTimeOffset = flpback_data.uiPbackTimeOffset;   	//如果回访的文件已经停止记录，此offset表示 lasttime 回退100ms数 。如果回访的文件正在记录 ，表示在当前时间 回退 100ms的数量。
										flpback_info1->uiLinkType = flpback_data.uiLinkType;				/*回放链路类型*/
									    flpback_info1->uiPbackExpectedTick = flpback_data.uiPbackExpectedTick;		/*回放节拍，用于回放端节拍验证*/
										flpback_info1->uiPBackFrameCount = flpback_data.uiPBackFrameCount;       //回放多少帧 就 自动停止 ，0表示不自动停止 	
									    flpback_info1->srioOffset = flpback_data.srioOffset;             //srio addr
									    memcpy(&flpback_info1->netSrcInfo,&flpback_data.netSrcInfo,sizeof(NetNodeInfo));
										flpback_info1->recd_chan_num = 8;//从哪个记录通道拿数据回放
										flpback_info1->pback_flag = 8;
										flpback_info1->netSrcInfo.port = flpback_data.netSrcInfo.port+1;
										boad_status.uiPbackPkgSize[8] = 0;
										cur_back_info.port[8] = chandata.port+1;
										pthread_t client_thread1;
										if (pthread_create(&client_thread1, &b, handle_40G_netcmd_pback, flpback_info1) != 0) {
			                            perror("pthread_create");
			                            
			                        	}
									}
								 if (pthread_create(&client_thread, &b, handle_40G_netcmd_pback, flpback_info) != 0) {
			                            perror("pthread_create");
			                            
			                        	}
								
	                        	}
							}
							
                        	
                        }
                        
                    }
                    else if(flpback_data.uiCmdPbackCmd == RM_STOP_PBACK)/*回放停止*/
                    {
                    	 if(flpback_data.uiLinkType == RAPIDIO_TYPE)
                    	 {
                    	  	chandata.uiSrioID = flpback_data.uiSrcChan;
                          	int ret = flpback_data.uiSrcChan-1;//get_recode_chan(1,&chandata);
                          	
                      		int rret = get_back_info_num(flpback_data.uiDstChan,1);
						//	printf("-RM_STOP_PBACK-ret=%d,rret=%d,uiDstChan=%d,fileplback_flag=%d\n",ret,rret,flpback_data.uiDstChan,current_recd_info[chandata.recd_chan_num].fileplback_flag);
							if((ret >= 0)&&(rret == -1))
							{
								if(current_recd_info[chandata.recd_chan_num].fileplback_flag>0)
								current_recd_info[chandata.recd_chan_num].fileplback_flag--;
								stop_back_info_num(flpback_data.uiDstChan,1);
								replay_flag[flpback_data.uiSrcChan-1] = 0xbb;
							//	printf("replay_flag[%d]=%d\n",flpback_data.uiSrcChan-1,replay_flag[flpback_data.uiSrcChan-1]);
								sem_post(&SRIOpback_semid[flpback_data.uiDstChan-1]);
								
								//ret = rio_dbrange_disable(sriommpinfo[flpback_data.uiDstChan].sriofd,flpback_data.sPbackDspInfo.srioId , 0x0000, 0xffff);
								//if (ret) {
								//	printf("Failed rio_dbrange_disable, err=%d\n", ret);
									
								//}
								
		
							}
                      	
						 }
						 else if((flpback_data.uiLinkType == TCP_TYPE)||(flpback_data.uiLinkType == UDP_TYPE))
						 {
						 	if(flpback_data.uiSrcChan == 3)
							{
								if (get_interface_ip(interfaces[2], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
										
							}
							else if(flpback_data.uiSrcChan == 4)
							{
									if (get_interface_ip(interfaces[3], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
							else if(flpback_data.uiSrcChan == 6)
							{
									if (get_interface_ip(interfaces[1], if_ip) < 0) {
							      
							        printf("ip addr is not exit!\n");
							    }
								
								chandata.ipaddr = inet_addr(if_ip);
							}
	                    	//chandata.ipaddr = flpback_data.netSrcInfo.ipaddr;
							//chandata.port = flpback_data.netSrcInfo.port;
							for(int i = 0; i < RM_MAX_CHAN_NUM; i++)
							{
							//printf("**i=%d,ipaddr=%x,%x,chandata.port=%d,DstChan=%d,uiDstChan=%d\n",i,cur_back_info.ipaddr[i],chandata.ipaddr,chandata.port,cur_back_info.DstChan[i],flpback_data.uiDstChan);
								if((cur_back_info.ipaddr[i] == chandata.ipaddr)&&(cur_back_info.DstChan[i]==flpback_data.uiDstChan))
								{
									chandata.port = cur_back_info.port[i];
									break;
								}
								else
								{
									chandata.port = 0;
								}
								//printf("**i=%d,ipaddr=%x,%x,chandata.port=%d\n",i,cur_back_info.ipaddr[i],chandata.ipaddr,chandata.port);
							}
	                        int ret = get_recode_chan(3,&chandata);
							int rret = get_back_info_num(chandata.port,0);
						//	printf("##chandata.recd_chan_num =%d--uiDstChan=%d-flpback_data.uiSrcChan=%d,ret=%d,rret=%d,chandata.port=%d\n",chandata.recd_chan_num ,flpback_data.uiDstChan,flpback_data.uiSrcChan,ret,rret,chandata.port);
							if((ret >= 0)&&(rret == -1))
							{
								if(chandata.recd_chan_num == 3)
								{
								printf("##current_recd_info[8].fileplback_flag=%d\n",current_recd_info[8].fileplback_flag);
									if(current_recd_info[8].fileplback_flag>0)
								current_recd_info[8].fileplback_flag--;

									cur_back_info.fileplback_flag[8] = 0;
									cur_back_info.port[8] = 0;
									cur_back_info.DstChan[8] = 0;
									cur_back_info.mode[8] = -1;
									cur_back_info.rechan[8] = -1;
								}
								if(current_recd_info[chandata.recd_chan_num].fileplback_flag>0)
								current_recd_info[chandata.recd_chan_num].fileplback_flag--;
								stop_back_info_num(chandata.port,0);

								
							}

						/*	for(int i = 0; i < RM_MAX_CHAN_NUM; i++)
							{
								
								if(cur_back_info.fileplback_flag[i] == 1)
								{
									cur_back_info.fileplback_flag[i] = 0;
									cur_back_info.port[i] = 0;
									cur_back_info.DstChan[i] = 0;
								}
									
								}*/
						}
					
                    }

				
					// flpback_data.netSrcInfo.ipaddr=client_socket.ipaddr;
	              //  flpback_data.netSrcInfo.port=client_socket.port;
	              //  memcpy(rev_cmd_req.pData,&flpback_data,RM_FIX_PDATA_LEN);
	               usleep(10000);
	                if(send(client_socket.socket_info,&rev_cmd_req, sizeof(RM_CMD_REQ_S),0)<0)
	                {
	                        printf("handle_heart_client send err!\n");
	                        
	                }
                }
                
                pthread_mutex_unlock(&handle_cmd_client_mutex);
            }

            tbytes_received = 0;
        }
        
       
        // 格式化时间戳
      //  char timestamp[32];
      //  snprintf(timestamp, sizeof(timestamp), "%.6lf", tv.tv_sec + tv.tv_usec / 1e6);

        // 写入文件
       // pthread_mutex_lock(&file_mutex);
      //  fprintf(output_file, "[TCP] %s: %zd bytes data\n", timestamp, bytes_received);
     //   fwrite(buffer, 1, bytes_received, output_file);
     //   fprintf(output_file, "\n"); // 分隔符
     //   fflush(output_file);
     //   pthread_mutex_unlock(&file_mutex);
    }

    if (bytes_received < 0) perror("recv hcb ");
    else printf("Client disconnected\n");
    close(client_socket.socket_info);
    free(arg);
    pthread_exit(NULL);
}




// 监听指定接口心跳的 TCP 连接
void *listen_heart_interface(void *arg) {
   
   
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

    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(HTPORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }

    printf("listen_heart_interface on port %d\n", HTPORT);

    while ((!rcv_exit[0])) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("accept");
            continue;
        }

        // 创建线程处理客户端
        IP_INFO_s*  ipinfo = malloc(sizeof(IP_INFO_s));
      
        ipinfo->socket_info = client_socket;
		ipinfo->port = HTPORT;
        printf("ipinfo->socket_info=%d,client_socket=%d\n",ipinfo->socket_info,client_socket);
      
        pthread_t client_thread;
        if (pthread_create(&client_thread, &b, handle_heart_client, ipinfo) != 0) {
            perror("pthread_create");
            close(client_socket);
        }
    }

    close(server_socket);
    pthread_exit(NULL);
}


void *listen_cmd_interface(void *arg) {
   
   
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

    // 绑定到指定接口的 IP 地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_socket);
        pthread_exit(NULL);
    }

    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_socket);
        pthread_exit(NULL);
    }

   printf("listen_cmd_interface on port %d\n", PORT);

    while ((!rcv_exit[0])) {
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
        ipinfo->port = PORT;
		ipinfo->ipaddr = client_addr.sin_addr.s_addr;
        printf("ipinfo->socket_info=%d,ipinfo->port=%x,ipinfo->ipaddr=%x,client_socket=%d\n",ipinfo->socket_info,ipinfo->port,ipinfo->ipaddr,client_socket);
        
        pthread_t client_thread;
        if (pthread_create(&client_thread, &b, handle_cmd_client, ipinfo) != 0) {
            perror("pthread_create");
            close(client_socket);
        }
    }

    close(server_socket);
    pthread_exit(NULL);
}


