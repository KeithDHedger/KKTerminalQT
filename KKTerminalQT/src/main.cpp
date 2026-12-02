/*
 *
 * ©K. D. Hedger. Thu 17 Oct 14:11:35 BST 2024 keithdhedger@gmail.com

 * This file (main.cpp) is part of KKTerminalQT.

 * KKTerminalQT is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * KKTerminalQT is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with KKTerminalQT.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "globals.h"

KKTerminalQTClass	*kkterminalqt=NULL;

void signalHandler(int signalNum)
{
	kkterminalqt->handleSignal(signalNum);
}

int main (int argc, char **argv)
{
	QApplication		*napp;
	QString			exstr;
	QDir				commsDir;
	int				status;
	bool				forcemult=false;
	bool				parse;
	int				adjargc=argc;

	napp=new QApplication(argc,argv);
	napp->setOrganizationName("KDHedger");
	napp->setApplicationName(PACKAGE_NAME);
	napp->setApplicationVersion(PACKAGE_VERSION);

	kkterminalqt=new KKTerminalQTClass(napp);
	signal(SIGUSR1,signalHandler);
	signal(SIGUSR2,signalHandler);
	signal(SIGTERM,signalHandler);
	signal(SIGINT,signalHandler);

	option	long_options[]=
		{
			{"key",required_argument,NULL,'k'},
			{"multi",no_argument,NULL,'m'},
			{"quit",no_argument,NULL,'q'},
			{"new-tab",required_argument,NULL,'n'},
			{"tab",no_argument,NULL,'t'},
			{"command",required_argument,NULL,'c'},
			{"theme",required_argument,NULL,'f'},
			{0,0,0,0}
		};
//no_argument
//required_argument
//optional_argument
//check cli args

	for(int j=1;j<argc;j++)
		{
			if(QString(argv[j]).contains(QRegularExpression(R"RX((-x|--execute\b)\s?=?(.*))RX")))
				{
					adjargc=j;
					for(int k=j;k<argc;k++)
						{
							exstr+=argv[k];
							exstr+=" ";
						}
					exstr=exstr.trimmed();
					QString fixed=exstr.replace(QRegularExpression(R"RX((-x|--execute\b)\s?=?(.*))RX"),"\\2");
					exstr=fixed;
					break;
				}
		}

	parse=kkterminalqt->cliargs.doCliArgs(adjargc,argv,long_options);

	if(parse==false)
		{
			QString		themes;
			QStringList	sl;
			fprintf(stderr,"%s",helpText);

			sl=QDir(QString("%1/themes").arg(QString("%1%2").arg(getenv("APPDIR")).arg(DATADIR))).entryList({ "*.colorscheme"}).replaceInStrings(".colorscheme","");

			sl<<QDir(QString("%1/usr/share/qtermwidget6/color-schemes").arg(getenv("APPDIR"))).entryList({ "*.colorscheme"}).replaceInStrings(".colorscheme","");

			sl.sort();
			themes=sl.join(", ");

			fprintf(stderr,"\nAvailable theme names ( case sensitive ):\n%s.\n",qPrintable(themes));

			delete kkterminalqt;
			delete napp;

			exit(0);
		}

	if(exstr.isEmpty()==false)
		kkterminalqt->cliargs.addPref("execcommand",exstr);

	if(kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("key")))
		{
			kkterminalqt->key=kkterminalqt->cliargs.getPrefValue("key").toString().toInt(nullptr,0);;
		}

	if(kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("multi")))
		{
			srandom(time(NULL));
			kkterminalqt->key=random();
			forcemult=true;
		}

	if(kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("command")) || kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("new-tab")) || kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("tab")) || kkterminalqt->cliargs.prefsData.contains(kkterminalqt->cliargs.hashFromKey("execcommand")))
		{
			kkterminalqt->startBlank=true;
		}

	SingleInstanceClass *siapp=new SingleInstanceClass("KKTerminalQT",kkterminalqt->key);
	fprintf(stderr,"msgKey=0x%x shmKey=0x%x\n",siapp->key,siapp->shmKey);

	if(forcemult==true)
		{
			QString	tstr;

			kkterminalqt->queueID=siapp->queueID;
			kkterminalqt->key=siapp->key;
			kkterminalqt->shmKey=siapp->shmKey;
			kkterminalqt->initApp(argc,argv);
			kkterminalqt->runCLICommands(siapp->queueID);
			kill(getpid(),SIGUSR1);
			kkterminalqt->application->setWindowIcon(QIcon(DATADIR "/pixmaps/" PACKAGE ".png"));
			siapp->isMulti=true;
			shmdt(siapp->queueAddr);
			shmctl(siapp->shmQueueID,IPC_RMID,NULL);

			if(QFileInfo::exists(QString("%1/.config/KDHedger/%2.conf").arg(getenv("HOME")).arg(PACKAGE_NAME))==true)
				QFile::copy(QString("%1/.config/KDHedger/%2.conf").arg(getenv("HOME")).arg(PACKAGE_NAME),QString("%1/.config/KDHedger/%2-%3.conf").arg(getenv("HOME")).arg(PACKAGE_NAME).arg(kkterminalqt->key));

			kkterminalqt->application->setApplicationName(QString("%1-%2").arg(PACKAGE_NAME).arg(kkterminalqt->key));
			tstr=kkterminalqt->application->applicationName();
			status=kkterminalqt->application->exec();
			msgctl(siapp->queueID,IPC_RMID,NULL);
			delete kkterminalqt;
			delete siapp;
			prefsClass::cleanTemp(tstr,true);
			return status;
		}

	if(siapp->running==true)
		{
			msgStruct	message;
			int			msglen;
			msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s","XXX");
			message.mType=KKTERMINALQTACTIVATE;
			msgsnd(siapp->queueID,&message,msglen,0);
			kkterminalqt->runCLICommands(siapp->queueID);
			kill(atoi(siapp->queueAddr),SIGUSR1);
			delete kkterminalqt;
			delete siapp;
			return(0);
		}
	else
		{
			kkterminalqt->queueID=siapp->queueID;
			kkterminalqt->key=siapp->key;
			kkterminalqt->shmKey=siapp->shmKey;
		}
   
	kkterminalqt->initApp(argc,argv);
	kkterminalqt->runCLICommands(siapp->queueID);
	kill(atoi(siapp->queueAddr),SIGUSR1);
	kkterminalqt->application->setWindowIcon(QIcon(DATADIR "/pixmaps/" PACKAGE ".png"));
	status=kkterminalqt->application->exec();

	prefsClass::cleanTemp(kkterminalqt->application->applicationName());
	delete kkterminalqt;
	shmctl(siapp->shmQueueID,IPC_RMID,NULL);
	msgctl(siapp->queueID,IPC_RMID,NULL);
	delete siapp;
	return status;
}
