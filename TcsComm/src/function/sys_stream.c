//#include "stdio.h"
//#include "stdlib.h"
//#include "string.h"
#include <errno.h>
#include "../../include/sys_define.h"

static	int	sys_strgetline(struct SYS_STRSTREAM *strp);
static	void	SysStream_printf(const char *format,...);
extern	void	my_printf(const char *format,...);

extern	struct	SYS_STRSTREAM *sys_openstream(char * path,char * mode)
{
	struct SYS_STRSTREAM *strp;
	FILE * fp;
	int     errno;
	
	fp=fopen( path, mode);
	if(fp==NULL){
		SysStream_printf("File open failed=%s.",path);
		SysStream_printf("errno=%d, str=%s.",errno,strerror(errno));
		return NULL;
	}
	strp=(struct SYS_STRSTREAM *)malloc(sizeof(struct SYS_STRSTREAM));
	if(strp==NULL){
		SysStream_printf("Error: malloc!");
		return NULL;
	}
	strp->fp=fp;
	strp->line=0;
	strp->pos=0;
	strp->fpos=0;
	strp->buf[0]='\0';
	return	strp;
}
extern	void	sys_strclose(struct SYS_STRSTREAM * strp)
{
	if(strp->fp!=NULL)
	{
		fclose(strp->fp);
		strp->fp=NULL;
	}
	
	if(strp!=NULL)
	{
		free(strp);
		strp=NULL;
	}
}
//extern	void	sys_strprintf(struct SYS_STRSTREAM * strp,const char *format,...)
//{
//	va_list _ap;
//	sys_strseeknext(strp);
//	fseek(strp->fp,strp->fpos+strp->pos,SEEK_SET);
//	va_start(_ap, format);
//	vfprintf(strp->fp,format, _ap);
//	va_end(_ap);
//	fseek(strp->fp,strp->fpos+strlen(strp->buf)+1,SEEK_SET);
//	strp->pos=strlen(strp->buf);
//}
//从文件读一行数据，去掉前面的空格，制表符等
extern	int	sys_strseeknext(struct SYS_STRSTREAM *strp)
{
	strp->pos=strlen(strp->buf);
	while(1){
		switch(strp->buf[strp->pos]){
			case	' ':    
			        strp->pos++;    
			        break;
			case	0x0a:	
			        if( (sys_strgetline(strp))==CM_ERROR ) 
						return CM_ERROR;
			        break;
			case	'\0':   
			        if( (sys_strgetline(strp))==CM_ERROR ) 
						return CM_ERROR;
			        break;
			case	'/':    
			        if(strp->buf[strp->pos+1]=='/') {
			        	if( (sys_strgetline(strp))==CM_ERROR ) 
							return CM_ERROR;
			        }
				else	
					return CM_OK; 
				break;
			case	'\t':   
			        strp->pos++;    
			        break;
			default:
				return CM_OK;
		}
	}
}
//从文件读一行数据到缓存
static	int	sys_strgetline(struct SYS_STRSTREAM *strp)
{
	strp->fpos=ftell(strp->fp);
	if(fgets(strp->buf,SYS_MAX_PER_LIN,strp->fp)==NULL){ //fgets()函数读取到它所遇到的第一个换行符的后面
		SysStream_printf("Unexpected file end reached! line=%d",strp->line);
		return CM_ERROR;
	}
	strp->line++;
	strp->pos=0;
	return CM_OK;
}
extern	int	sys_strftell(struct SYS_STRSTREAM * strp,int * line_p)
{
	*line_p=strp->line;
	strp->pos=strlen(strp->buf);
	return	strp->fpos+strp->pos;
}
extern	void	sys_strfseek(struct SYS_STRSTREAM * strp,int fpos,int line)
{	
	strp->line=line;	
	strp->fpos=fpos;
	fseek(strp->fp,fpos,SEEK_SET);
	strp->buf[0]='\0';
	strp->pos=0;
}
extern	int	sys_checkLBrkt(struct SYS_STRSTREAM * strp)
{
	char	current;
	sys_strseeknext(strp);
	current=strp->buf[strp->pos];
	if(current!='{'){
		SysStream_printf("line= %d, '{' was not found",strp->line);		
		return  CM_ERROR;
	}
	return  CM_OK;
}
extern	int	sys_checkRBrkt(struct SYS_STRSTREAM * strp)
{
	char	current;
	sys_strseeknext(strp);
	current=strp->buf[strp->pos++];
	if(current!='}'){
		SysStream_printf("line= %d, '}' was not found",strp->line);
		return  CM_ERROR;
	}
	return  CM_OK;
}
extern	int	sys_strfind(struct SYS_STRSTREAM * strp,char *buf,char *string)
{
	if(strstr(buf,string)==NULL) return CM_ERROR;
	return CM_OK;
}
extern	int	sys_strcpy(struct SYS_STRSTREAM * strp,char *buf,char *s_buf)
{
	char *first,*last;
	int  x,y;	
	if( (first=strchr(buf,'['))==NULL) {	    	  
		  SysStream_printf("Unexpected string! line=%d",strp->line);	
	    	  return  CM_ERROR;
	}	
	if( (last=strchr(buf,']'))==NULL) {	    	  
		  SysStream_printf("Unexpected string! line=%d",strp->line);	
	    	  return  CM_ERROR;
	}
	x = last - first-1;
	for(y=0;y<x;y++) {
		s_buf[y]= first[y+1];
		if(y>SYS_MAX_CHAR_LENGTH) return CM_ERROR;
	}
	s_buf[y]='\0';
	return  CM_OK;
}
extern	void	sys_strscanf(struct SYS_STRSTREAM * strp,char *s_buf)
{	
	int    i;			
	for(i=0;i<SYS_MAX_PER_LIN;i++) if(strp->buf[strp->pos++]=='"') break;
	i=0;	
	while(1) {	       	     
	     if(i>=SYS_MAX_CHAR_LENGTH) return;
	     if(strp->buf[strp->pos]=='"') {
	     	    s_buf[i]='\0';	     	 	     	    
	     	    strp->pos++;
	     	    return;
	     }	     	     	     
	     s_buf[i]=strp->buf[strp->pos];
	     i++;	 	
	     strp->pos++;     
	}
}
extern	int	sys_range_scanf(struct SYS_STRSTREAM * strp,int *min,int *max,int *step)
{
	int i,temp;		
	for(i=0;i<SYS_MAX_PER_LIN;i++) if(strp->buf[strp->pos++]=='"') break;		
	temp=sscanf(&strp->buf[strp->pos],"%d,%d,%d",min,max,step);		
	for(i=0;i<SYS_MAX_PER_LIN;i++) if(strp->buf[strp->pos++]=='"') break;	
	return temp;
}
extern	int	sys_precision_scanf(struct SYS_STRSTREAM * strp,int *m,int *n)
{
	int i,temp;		
	for(i=0;i<SYS_MAX_PER_LIN;i++) if(strp->buf[strp->pos++]=='"') break;		
	temp=sscanf(&strp->buf[strp->pos],"%d,%d",m,n);		
	for(i=0;i<SYS_MAX_PER_LIN;i++) if(strp->buf[strp->pos++]=='"') break;		
	return temp;
}

static void SysStream_printf(const char *format,...)
{
    char    str[MAX_DEBUG_LEN];
    va_list _ap;
    int     len;
    
    memset(str,0,MAX_DEBUG_LEN);
    va_start(_ap, format);
    len=vsnprintf(str,MAX_DEBUG_LEN,format, _ap);
    va_end(_ap);
    if(len==0) {
        return;
    }
    
    //my_printf("[board]: %s \n",str);
    printf("[sys_stream]: %s \n",str);
    
    return;
}
