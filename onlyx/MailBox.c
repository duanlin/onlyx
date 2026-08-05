#include <stdint.h>

#include "MailBox.h"

#include "SysCall.h"


int pushMail(MailBox* mailbox, void* mail, void* arg)
{
	unsigned nextline;
	
	nextline = (mailbox->pushline + 1) % mailbox->size;
	if(nextline == mailbox->takeline)
		return -1;
	
	mailbox->mails[mailbox->pushline] = mail;
	mailbox->args[mailbox->pushline] = arg;
	
	mailbox->pushline = nextline;
	
	return 0;
}

int sendMail(MailBox* mailbox, void* mail, void* arg)
{
	return (intptr_t)sysCall(SysCallSendMail, (void*)mailbox, mail, arg);
}

unsigned mailBoxPending(const MailBox* mailbox)
{
	return (mailbox->pushline + mailbox->size - mailbox->takeline) % mailbox->size;
}

int takeMail(MailBox* mailbox, void** mail, void** arg)
{
	if(mailbox->takeline == mailbox->pushline)
		return -1;
	
	if(mail) *mail = mailbox->mails[mailbox->takeline];
	if(arg) *arg = mailbox->args[mailbox->takeline];
	
	mailbox->takeline = (mailbox->takeline + 1) % mailbox->size;
	
	return 0;
}
