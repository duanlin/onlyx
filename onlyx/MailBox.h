#ifndef MAILBOX_H
#define MAILBOX_H


#ifdef __cplusplus
extern "C"
{
#endif


typedef struct
{
	unsigned size;
	
	unsigned pushline;
	unsigned takeline;
	
	void** mails;
	void** args;
	
} MailBox;


int pushMail(MailBox* mailbox, void* mail, void* arg);
int sendMail(MailBox* mailbox, void* mail, void* arg);

unsigned mailBoxPending(const MailBox* mailbox);

int takeMail(MailBox* mailbox, void** mail, void** arg);


#ifdef __cplusplus
}
#endif


#endif
