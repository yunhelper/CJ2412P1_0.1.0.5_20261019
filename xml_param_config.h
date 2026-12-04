#include<stdio.h>

#define SET_FILE_PATH "/sata/files/config/param.xml"
//参数配置结构�?
struct IP_INFO
{
	 char *eth0_ip;
	 char *eth1_ip;
	 char *can_bps;
	 char *g_file_size_save;
	 char *g_write_block_size;
     char *can_recv_id_time_set1;	//0xC7BA680
     char *can_recv_id_time_set2;	//0xC7BA685
     char *can_recv_id_time_set3;	//0xC7BA6B0
     char *can_recv_id_time_set4;	//0xC7BA6B7
     char *can_send_id_time_set1;	//0x18E880A6
	 char *can_send_id_time_set2;	//0x18E885A6
	 char *can_send_id_time_set3;	//0x18E8B0A6
	 char *can_send_id_time_set4;	//0x18E8B7A6
     char *can_recv_id_inquire1;	//0x18EAA680
	 char *can_recv_id_inquire2;	//0x18EAA685
	 char *can_recv_id_inquire3;	//0x18EAA6B0
	 char *can_recv_id_inquire4;	//0x18EAA6B7
	 char *can_send_id_hardwareinf;	//0x18F670A6
	 char *can_send_id_softinf;		//0x18F671A6
	 char *can_send_id_faultinf;	//0x18F672A6
	 char *can_send_id_setdata;		//0x18F674A6
     char *version;
	 char *hardware_version;
};

void * read_xml(struct IP_INFO *info);
void * write_xml();


