#include<stdio.h>
#include<libxml/xmlmemory.h>
#include<libxml/parser.h>
#include"xml_param_config.h"


void * read_xml(struct IP_INFO *info)
{
	//SET_FILE_PATH 为配置文件绝对路�?	
	printf("read xml \n");
	xmlDocPtr pDoc = xmlReadFile(SET_FILE_PATH, "UTF-8", XML_PARSE_RECOVER);
    //获取XML文档的指�?
    if(NULL == pDoc)
    {
        fprintf(stderr, "xmlParseFile Error in %s %d\n",__FUNCTION__, __LINE__);
         return((void *) -1) ;
    }

    xmlNodePtr pRoot = xmlDocGetRootElement(pDoc);
    if(NULL == pRoot)
    {
        fprintf(stderr, "xmlDocGetRootElement Error in %s %d\n", __FUNCTION__, __LINE__);
        xmlFreeDoc(pDoc);
        return ((void *) -1);
    }

    printf("Node name is %s!\n", pRoot->name);

    xmlNodePtr pFirst = pRoot->xmlChildrenNode;
    while(NULL != pFirst)
    {
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("eth0_ip")))
        {
             //printf("%s\n",xmlNodeGetContent(pFirst));
			 char *tmp= (char *)xmlNodeGetContent(pFirst);
			 info->eth0_ip=tmp;	
			 printf("info->eth0_ip=%s",info->eth0_ip);
 		 }
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("eth1_ip")))
		{
			  //printf("%s\n",xmlNodeGetContent(pFirst));
			  char *tmp1= (char *)xmlNodeGetContent(pFirst);
			  info->eth1_ip=tmp1;
			  printf("info->eth1_ip=%s\n",info->eth1_ip);  
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_bps")))
		{
			  //printf("%s\n",xmlNodeGetContent(pFirst));
			  char *tmp2= (char *)xmlNodeGetContent(pFirst);
			  info->can_bps=tmp2;
			  printf("info->can_bps=%s\n",info->can_bps);
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("g_file_size_save")))
		{
			  //printf("%s\n",xmlNodeGetContent(pFirst));
			  char *tmp3= (char *)xmlNodeGetContent(pFirst);
			  info->g_file_size_save=tmp3;
			  //printf("info->g_file_size_save=%s\n",info->g_file_size_save);
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("g_write_block_size")))
		{
			  //printf("%s\n",xmlNodeGetContent(pFirst));
			  char *tmp4= (char *)xmlNodeGetContent(pFirst);
			  info->g_write_block_size=tmp4;
			  //printf("info->g_write_block_size=%s\n",info->g_write_block_size);
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_time_set1")))
		{
			  char *tmp5= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_time_set1=tmp5;
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_time_set2")))
		{
			  char *tmp6= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_time_set2=tmp6;
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_time_set3")))
		{
			  char *tmp7= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_time_set3=tmp7;
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_time_set4")))
		{
			  char *tmp8= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_time_set4=tmp8;
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_time_set1")))
		{
			  char *tmp9= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_time_set1=tmp9;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_time_set2")))
		{
			  char *tmp10= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_time_set2=tmp10;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_time_set3")))
		{
			  char *tmp11= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_time_set3=tmp11;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_time_set4")))
		{
			  char *tmp12= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_time_set4=tmp12;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_inquire1")))
		{
			  char *tmp13= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_inquire1=tmp13;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_inquire2")))
		{
			  char *tmp14= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_inquire2=tmp14;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_inquire3")))
		{
			  char *tmp15= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_inquire3=tmp15;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_recv_id_inquire4")))
		{
			  char *tmp16= (char *)xmlNodeGetContent(pFirst);
			  info->can_recv_id_inquire4=tmp16;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_hardwareinf")))
		{
			  char *tmp17= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_hardwareinf=tmp17;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_softinf")))
		{
			  char *tmp18= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_softinf=tmp18;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_faultinf")))
		{
			  char *tmp19= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_faultinf=tmp19;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("can_send_id_setdata")))
		{
			  char *tmp20= (char *)xmlNodeGetContent(pFirst);
			  info->can_send_id_setdata=tmp20;
		}
        if(!xmlStrcmp(pFirst->name, (const xmlChar *)("version")))
		{
			  char *tmp21= (char *)xmlNodeGetContent(pFirst);
			  info->version=tmp21;
		}
		if(!xmlStrcmp(pFirst->name, (const xmlChar *)("hardware_version")))
		{
			  char *tmp22= (char *)xmlNodeGetContent(pFirst);
			  info->hardware_version=tmp22;
		}
		pFirst=pFirst->next;
    }
    xmlFreeDoc(pDoc);
    return 0;
}

void * write_xml()
{
	FILE *fp = fopen("/sata/files/config/param.xml", "w");
	if(NULL != fp){
		printf("%p is created.\n", fp);
	}
	fprintf(fp,"%s","<param_config>\n");
	fprintf(fp,"%s","   <eth0_ip>192.168.1.33</eth0_ip>\n");
	fprintf(fp,"%s","   <eth1_ip>192.168.2.33</eth1_ip>\n");
	fprintf(fp,"%s","   <can_bps>250</can_bps>\n");
	fprintf(fp,"%s","   <g_file_size_save>20971520</g_file_size_save>\n");
	fprintf(fp,"%s","   <g_write_block_size>91000</g_write_block_size>\n");
    fprintf(fp,"%s","   <can_recv_id_time_set1>209430144</can_recv_id_time_set1>\n");
    fprintf(fp,"%s","   <can_recv_id_time_set2>209430149</can_recv_id_time_set2>\n");
    fprintf(fp,"%s","   <can_recv_id_time_set3>209430192</can_recv_id_time_set3>\n");
    fprintf(fp,"%s","   <can_recv_id_time_set4>209430199</can_recv_id_time_set4>\n");	
	fprintf(fp,"%s","   <can_send_id_time_set1>417890470</can_send_id_time_set1>\n");
    fprintf(fp,"%s","   <can_send_id_time_set2>417891750</can_send_id_time_set2>\n");
    fprintf(fp,"%s","   <can_send_id_time_set3>417902758</can_send_id_time_set3>\n");
    fprintf(fp,"%s","   <can_send_id_time_set4>417904550</can_send_id_time_set4>\n");
	fprintf(fp,"%s","   <can_recv_id_inquire1>418031232</can_recv_id_inquire1>\n");
    fprintf(fp,"%s","   <can_recv_id_inquire2>418031237</can_recv_id_inquire2>\n");
    fprintf(fp,"%s","   <can_recv_id_inquire3>418031280</can_recv_id_inquire3>\n");
    fprintf(fp,"%s","   <can_recv_id_inquire4>418031287</can_recv_id_inquire4>\n");	
	fprintf(fp,"%s","   <can_send_id_hardwareinf>418803878</can_send_id_hardwareinf>\n");
    fprintf(fp,"%s","   <can_send_id_softinf>418804134</can_send_id_softinf>\n");
    fprintf(fp,"%s","   <can_send_id_faultinf>418804390</can_send_id_faultinf>\n");
    fprintf(fp,"%s","   <can_send_id_setdata>418804902</can_send_id_setdata>\n");
    fprintf(fp,"%s","   <version>R/SX022(2)-1/2_0.1.0.3*</version>\n");
	fprintf(fp,"%s","	<hardware_version>SX022(2)-1*F|22401001*</hardware_version>\n");
	fprintf(fp,"%s","</param_config>\n");
	fclose(fp);
	return 0;
}


