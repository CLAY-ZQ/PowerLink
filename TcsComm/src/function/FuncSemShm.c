#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#ifndef _WIN32
#include <sys/sem.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <errno.h>
#include "FuncSemShm.h"

static int rc_p_sem(int sem_order, int sem_id)
{
    struct  sembuf  p_buf;
    int ret_code = 1;

    p_buf.sem_num = sem_order ;
    p_buf.sem_op = -1 ;
    p_buf.sem_flg = SEM_UNDO ;

    while (ret_code)
    {
        ret_code = semop(sem_id, &p_buf, 1);

        if ( (ret_code == ( -1 )) && (errno != EINTR) )
        {
            return( -1 );
        }
    }

    return( 0 );
}

static int rc_v_sem( int sem_order, int sem_id)
{
    struct  sembuf  v_buf;
    int ret_code = 1;

    v_buf.sem_num = sem_order ;
    v_buf.sem_op = 1 ;
    v_buf.sem_flg = SEM_UNDO ;

    while (ret_code)
    {
        ret_code = semop(sem_id, &v_buf, 1);
        if ( (ret_code == ( -1 )) && (errno != EINTR) )
        {
            return( -1 );
        }
    }

    return( 0 );
}

int rc_sem_init()
{
    int i, status;
    int sem_id;
    union semun
    {
        int val;
        struct semids_ds *buf;
        unsigned short *array;
        struct seminfo  *__buf;
    } arg;
    arg.val=1;

    sem_id = semget( RTCOMM_COMM104_SEM_KEY, 1, 0);
    if( sem_id < 0 )
    {
        sem_id = semget(RTCOMM_COMM104_SEM_KEY, 1, 0666|IPC_EXCL|IPC_CREAT);
        if(sem_id < 0)
        {
            if( (sem_id=semget(RTCOMM_COMM104_SEM_KEY, 1, 0 )) < 0 )
            {
                printf("semget exit ! errno=%d\n", errno);
                exit( 1 );
            }
        }
        for(i=0; i<1; i++)
        {
            status = semctl(sem_id, i, SETVAL, arg);
            if( status < 0 )
            {
                printf("smmg: semctl exit ! errno=%d\n", errno);
                exit( 1 );
            }
        }
    }
    return sem_id;
}

//---shm---
static char* rc_shm_init(int shmsize)
{
    int shmid;
    char *shmptr = NULL;

    shmid = shmget(RTCOMM_COMM104_SHM_KEY, shmsize, 0666 | IPC_CREAT | IPC_EXCL);
    if(shmid < 0 && errno == EEXIST)
    {
        shmid = shmget(RTCOMM_COMM104_SHM_KEY, shmsize, 0666);
    }
    if( shmid < 0 )
    {
        printf("powerlink rc shmget exit ! errno = %d\n", errno );
        exit( 1 );
    }
    if((shmptr = (char *)shmat(shmid, 0, 0)) == (char *)(-1))   //加载共享内存
    {
        printf("rc shmat exit ! errno = %d\n", errno );
        exit( 1 );
    }
}

int rc_shm_read(int sem_id, RC_YK_DATA* rcdat_ptr, RC_YK_INFO* yk_info_ptr)
{
    int iread_res = -1;
    if (rcdat_ptr == NULL) return iread_res;

    rc_p_sem(RC_SEM_NO, sem_id);
    if (rcdat_ptr->iread_ptr != rcdat_ptr->iwrite_ptr)
    {
        iread_res = rcdat_ptr->iread_ptr;
        //直接拷贝
        memcpy(yk_info_ptr, &rcdat_ptr->rc_msg[rcdat_ptr->iread_ptr], sizeof(RC_YK_INFO));
        rcdat_ptr->iread_ptr++;
        if (rcdat_ptr->iread_ptr == RC_SHM_SIZE)
            rcdat_ptr->iread_ptr = 0;
    }
    rc_v_sem(RC_SEM_NO, sem_id);

    return iread_res;
}

void rc_shm_write(int sem_id, RC_YK_DATA* rcdat_ptr, RC_YK_INFO* yk_info)
{
    if(rcdat_ptr == NULL || yk_info == NULL) return;

    rc_p_sem(RC_SEM_NO, sem_id);
    memcpy(&rcdat_ptr->rc_msg[rcdat_ptr->iwrite_ptr], yk_info, sizeof(RC_YK_INFO));
    rcdat_ptr->iwrite_ptr++;
    if(rcdat_ptr->iwrite_ptr == RC_SHM_SIZE)
        rcdat_ptr->iwrite_ptr = 0;
    rc_v_sem(RC_SEM_NO, sem_id);
}

RC_YK_DATA* rc_shmdat_init(int sem_id)
{
    RC_YK_DATA* rcdat_ptr = NULL;
    rcdat_ptr = (RC_YK_DATA*)rc_shm_init(sizeof(RC_YK_DATA));
    if(rcdat_ptr == NULL)return NULL;
    
    rc_p_sem(RC_SEM_NO, sem_id);
    memset(rcdat_ptr, 0x00, sizeof(RC_YK_DATA));
    rc_v_sem(RC_SEM_NO, sem_id);
    return rcdat_ptr;
}
#endif






