#include "processes/ProcessController.h"
#include "monitoring/ProcReader.h"
#include <cerrno>
#include <csignal>
#include <cstring>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
namespace taskmanager { namespace {
ProcessOperationResult fail(const QString &p){return {false,p+QStringLiteral(": ")+QString::fromLocal8Bit(std::strerror(errno))};}
int pidfdOpen(int pid){
#ifdef SYS_pidfd_open
return static_cast<int>(syscall(SYS_pidfd_open,pid,0));
#else
errno=ENOSYS;return -1;
#endif
}
int pidfdSignal(int fd,int sig){
#ifdef SYS_pidfd_send_signal
return static_cast<int>(syscall(SYS_pidfd_send_signal,fd,sig,nullptr,0));
#else
errno=ENOSYS;return -1;
#endif
}
}
ProcessOperationResult ProcessController::validateIdentity(const ProcessInfo&p)const{if(p.processId<=1||p.processId==static_cast<int>(getpid()))return{false,QStringLiteral("This protected process cannot be modified")};ProcessStatData n;std::string e;if(!ProcReader::readProcessStat(n,e,"/proc/"+std::to_string(p.processId)+"/stat"))return{false,QStringLiteral("Process is no longer available")};if(n.startTimeTicks!=p.startTimeTicks)return{false,QStringLiteral("Process identity changed; refusing PID reuse")};return{true,{}};}
static ProcessOperationResult signalProcess(const ProcessInfo&p,int sig,const QString&label,const ProcessController&c){auto v=c.validateIdentity(p);if(!v.success)return v;int fd=pidfdOpen(p.processId);if(fd>=0){int rc=pidfdSignal(fd,sig);int saved=errno;close(fd);errno=saved;return rc==0?ProcessOperationResult{true,label+QStringLiteral(" sent via pidfd")}:fail(QStringLiteral("Unable to signal process"));}if(errno!=ENOSYS&&errno!=EINVAL)return fail(QStringLiteral("Unable to open pidfd"));return kill(p.processId,sig)==0?ProcessOperationResult{true,label+QStringLiteral(" sent (legacy fallback)")}:fail(QStringLiteral("Unable to signal process"));}
ProcessOperationResult ProcessController::terminate(const ProcessInfo&p)const{return signalProcess(p,SIGTERM,QStringLiteral("SIGTERM"),*this);}
ProcessOperationResult ProcessController::forceKill(const ProcessInfo&p)const{return signalProcess(p,SIGKILL,QStringLiteral("SIGKILL"),*this);}
ProcessOperationResult ProcessController::setNice(const ProcessInfo&p,int n)const{if(n<-20||n>19)return{false,QStringLiteral("Nice value must be between -20 and 19")};auto v=validateIdentity(p);if(!v.success)return v;return setpriority(PRIO_PROCESS,p.processId,n)==0?ProcessOperationResult{true,QStringLiteral("Priority updated")}:fail(QStringLiteral("Unable to set priority"));}
ProcessOperationResult ProcessController::currentNice(const ProcessInfo&p,int&n)const{auto v=validateIdentity(p);if(!v.success)return v;errno=0;n=getpriority(PRIO_PROCESS,p.processId);return errno==0?ProcessOperationResult{true,{}}:fail(QStringLiteral("Unable to read priority"));}
}
