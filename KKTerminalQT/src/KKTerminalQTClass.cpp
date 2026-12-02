/*
 *
 * ©K. D. Hedger. Thu 17 Oct 13:54:05 BST 2024 keithdhedger@gmail.com

 * This file (KKTerminalQTClass.cpp) is part of KKTerminalQT.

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

#include "KKTerminalQTClass.h"

KKTerminalQTClass::KKTerminalQTClass(QApplication *app)
{
	this->application=app;
}

KKTerminalQTClass::~KKTerminalQTClass()
{
	if(this->mainWindow!=NULL)
		this->writeExitData();
	delete this->mainWindow;
}

void KKTerminalQTClass::rebuildSnips(void)
{
	QAction	*menuitem;
	this->snipsMenu->clear();
	menuitem=new QAction(QIcon::fromTheme("list-add"),"Add Clipboard to snippits",this->snipsMenu);
	this->snipsMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this](bool checked)
		{
			if(this->application->clipboard()->text(QClipboard::Clipboard).isEmpty()==false)
				{
					QFile file(QString("%1/.config/kkterminalqt.snippits").arg(getenv("HOME")));
					if(file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
						{
							QTextStream out(&file);
							out <<this->application->clipboard()->text(QClipboard::Clipboard)<<Qt::endl;
							file.close();
						}
					else
						return;
				}
			this->rebuildSnips();
		});
	menuitem=new QAction(QIcon::fromTheme("list-add"),"Add Selection to snippits",this->snipsMenu);
	this->snipsMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this](bool checked)
		{
			if(this->application->clipboard()->text(QClipboard::Selection).isEmpty()==false)
				{
					QFile file(QString("%1/.config/kkterminalqt.snippits").arg(getenv("HOME")));
					if(file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
						{
							QTextStream out(&file);
							out <<this->application->clipboard()->text(QClipboard::Selection)<<Qt::endl;
							file.close();
						}
					else
						return;
				}
			this->rebuildSnips();
		});

	menuitem=new QAction(QIcon::fromTheme("view-refresh"),"Reload snippits file",this->snipsMenu);
	this->snipsMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this](bool checked)
		{
			this->rebuildSnips();
		});

	this->snipsMenu->addSeparator();
	QFile file(QString("%1/.config/kkterminalqt.snippits").arg(getenv("HOME")));
	QString snips;
	if(file.open(QFile::ReadOnly | QFile::Text))
		{
			QAction	*menuitem;
			while(!file.atEnd())
				{
					snips=file.readLine().trimmed();
					if(snips.isEmpty()==false)
						{
							menuitem=new QAction(snips,this->snipsMenu);
							this->snipsMenu->addAction(menuitem);
							QObject::connect(menuitem,&QAction::triggered,[this,menuitem](bool checked)
								{
									if(this->mainNotebook->count()==0)
										return;

									QChar	term=' ';
									if(QGuiApplication::keyboardModifiers()!=Qt::ShiftModifier)
										term='\n';

									qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("%1%2").arg(menuitem->text()).arg(term));
								});
						}
				}
			file.close();
		}
}

void KKTerminalQTClass::buildMainGui(void)
{
	QAction	*menuitem;

	this->mainWindow=new QMainWindow;
	this->mainNotebook=new QTabWidget(this->mainWindow);
	this->menuBar=new QMenuBar(this->mainWindow);

	this->fileMenu=new QMenu("&File",this->menuBar);
	this->menuBar->addMenu(this->fileMenu);
	this->mainNotebook->setTabsClosable(true);
	this->mainNotebook->setMovable(true);
	QObject::connect(this->mainNotebook,&QTabWidget::tabCloseRequested,[this](int index)
		{
			this->currentConsole=NULL;
			delete this->mainNotebook->widget(index);
			if(this->mainNotebook->count()==0)
				{
					this->snipsMenu->setEnabled(false);
					this->editMenu->setEnabled(false);
				}
		});
	QObject::connect(this->mainNotebook,&QTabWidget::currentChanged,[this](int index)
		{
			if(this->currentConsole!=NULL)
				{
					QTermWidget *t=qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()));
					if(t!=NULL)
						this->setTitles(t);
			}
		});
	
//new
	menuitem=new QAction(QIcon::fromTheme("document-new"),"&New",this->fileMenu);
	this->fileMenu->addAction(menuitem);
	menuitem->setShortcut(QKeySequence::New);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			this->addTerminal();
			qApp->processEvents();
			this->mainNotebook->setCurrentIndex(this->mainNotebook->count()-1);
			this->setTitles(this->currentConsole);
		});

//clear
	menuitem=new QAction(QIcon::fromTheme("edit-clear"),"C&lear Terminal",this->fileMenu);
	this->fileMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			if(this->mainNotebook->count()==0)
				return;
			qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->clear();
			qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText("\n");
		});

//close
	menuitem=new QAction(QIcon::fromTheme("window-close"),"&Close",this->fileMenu);
	this->fileMenu->addAction(menuitem);
	menuitem->setShortcut(QKeySequence::Close);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			delete this->mainNotebook->widget(this->mainNotebook->currentIndex());
			if(this->mainNotebook->count()==0)
				{
					this->currentConsole=NULL;
					this->snipsMenu->setEnabled(false);
					this->editMenu->setEnabled(false);
				}
	});

//prefs
	menuitem=new QAction(QIcon::fromTheme("preferences-system"),"&Preferences",this->fileMenu);
	this->fileMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			QStringList	prfs;
			QStringList	themes=QTermWidget::availableColorSchemes();
			prefsClass	newprefs;

			themes.sort();
			prfs<<"combostart"<<THEMEPREFSNAME<<this->theme<<themes<<"comboend"<<"font"<<FONTPREFSNAME<<"Monospace,10,-1,5,50,0,0,0,0,0"<<"check"<<BLINKPREFSNAME<<"0"<<"check"<<CONFIRMPASTEPREFSNAME<<"0"<<"check"<<CLOSETABONEXITPREFSNAME<<"0";

			//newprefs.createDialog(PACKAGE_STRING,prfs);
			newprefs.createDialog(this->application->applicationName(),prfs);
			newprefs.runDialog();
			if(newprefs.dialogPrefs.valid==true)
				{
					
					this->theme=newprefs.dialogPrefs.comboBoxes.value(THEMEBOX)->currentText();
					this->font.fromString(newprefs.dialogPrefs.fontBoxes.value(FONTBOX)->text());
					this->blinkCursor=newprefs.dialogPrefs.checkBoxes.value(BLINKBOX)->isChecked();
					this->confirmMLPaste=newprefs.dialogPrefs.checkBoxes.value(CONFIRMPASTEBOX)->isChecked();
					if(this->mainNotebook->count()==0)
						return;

					qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->setColorScheme(this->theme);
					qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->setTerminalFont(this->font);
					qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->setBlinkingCursor(this->blinkCursor);
					qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->setConfirmMultilinePaste(this->confirmMLPaste);
				}
		});
//quit
	menuitem=new QAction(QIcon::fromTheme("application-exit"),"&Quit",this->fileMenu);
	this->fileMenu->addAction(menuitem);
	menuitem->setShortcut(QKeySequence::Quit);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			this->application->quit();
		});
//edit menu
	this->editMenu=new QMenu("&Edit",this->menuBar);
	this->menuBar->addMenu(this->editMenu);
//copy
	menuitem=new QAction(QIcon::fromTheme("edit-copy"),"&Copy",this->editMenu);
	menuitem->setShortcut(QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_C));
	this->editMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->copyClipboard();
		});
//paste
	menuitem=new QAction(QIcon::fromTheme("edit-paste"),"&Paste",this->editMenu);
	menuitem->setShortcut(QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_V));
	this->editMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->pasteClipboard();
		});

//paste in quotes
	menuitem=new QAction(QIcon::fromTheme("edit-paste"),"&Paste In Quotes",this->editMenu);
	this->editMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("'%1'").arg(QGuiApplication::clipboard()->text(QClipboard::Clipboard)));
		});

//snipits menu
	this->snipsMenu=new QMenu("&Snippets",this->menuBar);
	this->menuBar->addMenu(this->snipsMenu);
	this->rebuildSnips();

//help menu
	this->helpMenu=new QMenu("&Help",this->menuBar);
	this->menuBar->addMenu(this->helpMenu);
//about
	menuitem=new QAction(QIcon::fromTheme("help-about"),"&About",this->helpMenu);
	this->helpMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			QString namehold=this->application->applicationName();
			this->application->setApplicationName(PACKAGE_NAME);		
			AboutBoxClass *about=new AboutBoxClass(qApp->activeWindow(),QString("%1/pixmaps/KKTerminalQT.png").arg(this->realDataDir));
			QFile	file(QString("%1/docs/gpl-3.0.txt").arg(this->realDataDir));
							
			if(file.open(QIODevice::ReadOnly | QIODevice::Text))
				{
					QTextStream in(&file);
					about->licence=in.readAll();
					file.close();
				}
			about->credits=credits;
			about->setHomepage(QString("%1").arg(GLOBALWEBSITE),"Home Page");
			about->setBodyText("A simple low resource Terminal emulator");
			about->showAboutQtButton(true);
			about->showLicenceButton(true);
			about->showCreditsButton(true);

			about->runAbout();
			this->application->setApplicationName(namehold);
		});

//help
	menuitem=new QAction(QIcon::fromTheme("help-contents"),"&Help",this->helpMenu);
	this->helpMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			if(this->mainNotebook->count()==0)
				return;
			const int	fd=qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->getPtySlaveFd();
			if(fcntl(fd, F_GETFD) != -1)
				{
					QString		themes;
					QStringList	sl;

					sl=QDir(QString("%1/themes").arg(QString("%1%2").arg(getenv("APPDIR")).arg(DATADIR))).entryList({ "*.colorscheme"}).replaceInStrings(".colorscheme","");

					sl<<QDir(QString("%1/usr/share/qtermwidget6/color-schemes").arg(getenv("APPDIR"))).entryList({ "*.colorscheme"}).replaceInStrings(".colorscheme","");

					sl.sort();
					themes=sl.join(", ");
					themes=QString("\nAvailable theme names ( case sensitive ):\n%1.\n").arg(themes);

					write(fd,helpText,strlen(helpText));
					write(fd,qPrintable(themes),strlen(qPrintable(themes)));

					qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("\n"));
				}
		});

//info
	menuitem=new QAction(QIcon::fromTheme("dialog-info"),QString("Copy msgKey to clipboard (0x%1)").arg(QString::number(this->key,16)),this->helpMenu);
	this->helpMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			qApp->clipboard()->setText(QString("0x%1").arg(QString::number(this->key,16)));
		});

	menuitem=new QAction(QIcon::fromTheme("dialog-info"),QString("Copy shmKey to clipboard (0x%1)").arg(QString::number(this->shmKey,16)),this->helpMenu);
	this->helpMenu->addAction(menuitem);
	QObject::connect(menuitem,&QAction::triggered,[this]()
		{
			qApp->clipboard()->setText(QString("0x%1").arg(QString::number(this->shmKey,16)));
		});

	this->mainWindow->setMenuBar(this->menuBar);
	this->mainWindow->setCentralWidget(this->mainNotebook);

	if(this->startBlank==false)
		this->addTerminal();
}

void KKTerminalQTClass::addTerminal(void)
{
	QTermWidget		*newconsole;

	newconsole=new QTermWidget(0,this->mainWindow);
	newconsole->setWorkingDirectory(getenv("HOME"));

	QObject::connect(newconsole,&QTermWidget::receivedData,[this,newconsole](const QString text)
		{
			if(this->currentConsole==newconsole)
				this->setTitles(newconsole);
		});

	QObject::connect(newconsole,&QTermWidget::termGetFocus,[this,newconsole]()
		{
			this->mainWindow->setWindowTitle(newconsole->workingDirectory());
			this->currentConsole=newconsole;
			this->setTitles(newconsole);
		});

	QObject::connect(newconsole,&QTermWidget::finished,[this,newconsole]()
		{
			if(this->closeTabOnExit==false)
				return;
			for(int j=0;j<this->mainNotebook->count();j++)
				{
					if(this->mainNotebook->widget(j)==newconsole)
						this->mainNotebook->removeTab(j);
				}
		});
	newconsole->setContextMenuPolicy(Qt::CustomContextMenu);
	newconsole->setBlinkingCursor(this->blinkCursor);
	newconsole->setConfirmMultilinePaste(this->confirmMLPaste);

	QObject::connect(newconsole,&QWidget::customContextMenuRequested,[this,newconsole](const QPoint pos)
		{
			QPoint	globalpos=newconsole->mapToGlobal(pos);
			QMenu	cmenu;
			QAction	copyitem(QIcon::fromTheme("edit-copy"),"Copy");
			QAction	pasteitem(QIcon::fromTheme("edit-paste"),"Paste");
			QAction	pasteinitem(QIcon::fromTheme("edit-paste"),"Paste In Quotes");
			QAction	clearitem(QIcon::fromTheme("edit-clear"),"Clear Terminal");

			copyitem.setData(QVariant(101));
			cmenu.addAction(&copyitem);
			pasteitem.setData(QVariant(102));
			cmenu.addAction(&pasteitem);
			pasteinitem.setData(QVariant(103));
			cmenu.addAction(&pasteinitem);
			clearitem.setData(QVariant(104));
			cmenu.addAction(&clearitem);

			cmenu.addSeparator();
			cmenu.addMenu(this->snipsMenu);

			QAction	*selecteditem=cmenu.exec(globalpos);
			if(selecteditem!=NULL)
				{
					switch(selecteditem->data().toInt())
						{
							case 101:
							newconsole->copyClipboard();
							break;
							case 102:
								newconsole->pasteClipboard();
								break;
							case 103:
								newconsole->sendText(QString("'%1'").arg(QGuiApplication::clipboard()->text(QClipboard::Clipboard)));
								break;
							case 104:
								newconsole->sendText("\n");
								newconsole->clear();
								break;
						}
				}
	});

	newconsole->addCustomColorSchemeDir(QString("%1/themes").arg(this->realDataDir));
	newconsole->addCustomColorSchemeDir(QString("%1/usr/share/qtermwidget6/color-schemes").arg(getenv("APPDIR")));

	newconsole->setColorScheme(this->theme);
	newconsole->setTerminalFont(this->font);
	newconsole->setKeyBindings("linux");
	newconsole->setScrollBarPosition(QTermWidget::ScrollBarRight);
	int tn=this->mainNotebook->addTab(newconsole,QString("Terminal %1").arg(this->termNumber++));
	if(this->currentConsole!=NULL)
		{
			newconsole->setWorkingDirectory(this->currentConsole->workingDirectory());
		}
	newconsole->startShellProgram();
	newconsole->setFocus();
	this->snipsMenu->setEnabled(true);
	this->editMenu->setEnabled(true);
}

void KKTerminalQTClass::handleSignal(int signum)
{
	switch(signum)
		{
			case SIGUSR2:
				fprintf(stderr,"msgKey=0x%x\n",this->key);
				break;
			case SIGUSR1:
				this->doTimer();
				break;
			case SIGTERM:
			case SIGINT:
				this->application->quit();
				break;
			default:
				break;
		}
}

void KKTerminalQTClass::runCLICommands(int quid)
{
	msgStruct	message;
	int			msglen;
	QString		opensessionname;
	QStringList	list;
	char			*pathtopwd;

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("quit")))
		{
 			msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s","quit");
			message.mType=KKTERMINALQTQUIT;
			msgsnd(quid,&message,msglen,0);
		}

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("new-tab")))
		{
 			for(int j=0;j<this->cliargs.getPrefValue("new-tab").toStringList().size();j++)
				{
					msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s",qPrintable(this->cliargs.getPrefValue("new-tab").toStringList().at(j)));
					message.mType=KKTERMINALQTNEW;
					msgsnd(quid,&message,msglen,0);
				}
		}

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("tab")))
		{
 			for(int j=0;j<this->cliargs.getPrefValue("tab").toStringList().size();j++)
				{
					msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s",getenv("PWD"));
					message.mType=KKTERMINALQTNEWHERE;
					msgsnd(quid,&message,msglen,0);
				}
		}

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("command")))
		{
 			for(int j=0;j<this->cliargs.getPrefValue("command").toStringList().size();j++)
				{
					msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s",qPrintable(this->cliargs.getPrefValue("command").toStringList().at(j)));
					message.mType=KKTERMINALQTNEWCOMMAND;
					msgsnd(quid,&message,msglen,0);
			}
		}

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("theme")))
		{
 			for(int j=0;j<this->cliargs.getPrefValue("theme").toStringList().size();j++)
				{
					msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s",qPrintable(this->cliargs.getPrefValue("theme").toStringList().at(j)));
					message.mType=KKTERMINALQTRELOADTHEME;
					msgsnd(quid,&message,msglen,0);
				}
		}

	if(this->cliargs.prefsData.contains(this->cliargs.hashFromKey("execcommand")))
		{
			// qDebug()<<">>>>>"<<this->cliargs.getPrefValue("execcommand").toStringList().at(0);
			 msglen=snprintf(message.mText,MAXMSGSIZE-1,"%s",qPrintable(this->cliargs.getPrefValue("execcommand").toStringList().at(0)));
					message.mType=KKTERMINALQTEXECCOMM;
					msgsnd(quid,&message,msglen,0);

		}
	this->doTimer();
}

void KKTerminalQTClass::doTimer(void)
{
	int			retcode=0;
	msgStruct	buffer;

	while(retcode!=-1)
		{
			buffer.mText[0]=0;
			retcode=msgrcv(this->queueID,&buffer,MAXMSGSIZE,MSGANY,IPC_NOWAIT);
			buffer.mText[retcode]=0;
			if(retcode!=-1)
				{
					switch(buffer.mType)
						{
							case KKTERMINALQTHELP:
								qDebug()<<"do help";
								break;
							case KKTERMINALQTEXECCOMM:
							{
									this->addTerminal();
									this->mainNotebook->setCurrentIndex(this->mainNotebook->count()-1);
									qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("%1\n").arg(buffer.mText));
									QString tabtxt=QDir(buffer.mText).dirName();
									if(tabtxt.isEmpty()==true)
										tabtxt="/";
										}
								break;
							case KKTERMINALQTRELOADTHEME:
								{
									for(int j=0;j<this->mainNotebook->count();j++)
										{
											this->mainNotebook->setCurrentIndex(j);
											qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->setColorScheme(buffer.mText);
										}
									this->theme=buffer.mText;
									this->newprefs.setPrefValue(THEMEPREFSNAME,QString(buffer.mText));
									//this->newprefs.writeSinglePref(THEMEPREFSNAME);
								}
								break;
							case KKTERMINALQTQUIT:
								this->application->quit();
								break;
							case KKTERMINALQTNEW:
								{
									this->addTerminal();
									this->mainNotebook->setCurrentIndex(this->mainNotebook->count()-1);
									qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->changeDir(buffer.mText);
									QString tabtxt=QDir(buffer.mText).dirName();
									if(tabtxt.isEmpty()==true)
										tabtxt="/";
									this->mainNotebook->setTabText(this->mainNotebook->currentIndex(),tabtxt);
								}
								break;
							case KKTERMINALQTNEWHERE:
								{
									this->addTerminal();
									this->mainNotebook->setCurrentIndex(this->mainNotebook->count()-1);
									qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->changeDir(buffer.mText);
									QString tabtxt=QDir(buffer.mText).dirName();
									if(tabtxt.isEmpty()==true)
										tabtxt="/";
									this->mainNotebook->setTabText(this->mainNotebook->currentIndex(),tabtxt);
								}
								break;
							case KKTERMINALQTNEWCOMMAND:
								{
									this->addTerminal();
									this->mainNotebook->setCurrentIndex(this->mainNotebook->count()-1);
									qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("%1\n").arg(buffer.mText));
									QString tabtxt=QDir(buffer.mText).dirName();
									if(tabtxt.isEmpty()==true)
										tabtxt="/";
								}
								break;
							case KKTERMINALSENDTEXT:
								qobject_cast<QTermWidget*>(this->mainNotebook->widget(this->mainNotebook->currentIndex()))->sendText(QString("%1\n").arg(buffer.mText));
								break;
							case KKTERMINALQTACTIVATE:
								this->mainWindow->activateWindow();
								this->mainWindow->raise();
								break;
						}
				}
		}

	if(this->prefsMsgTimer==-1)
		{
			this->prefsMsgTimer=2000;
			this->checkMessages=new QTimer();
			QObject::connect(this->checkMessages,&QTimer::timeout,[this]()
				{
					this->doTimer();
				});
			this->checkMessages->start(this->prefsMsgTimer);
		}
}

void KKTerminalQTClass::initApp(int argc,char** argv)
{
	QSettings	prefs;
	QStringList	prfs={"term/Font","term/Theme","term/BlinkCursor","term/ConfirmPaste","term/CloseTabOnExit"};

	this->realDataDir=QString("%1%2").arg(getenv("APPDIR")).arg(DATADIR);

	this->theme=this->newprefs.addPrefSavedValue("term/Theme",QVariant("Linux")).toString();
	this->font.fromString(this->newprefs.addPrefSavedValue("term/Font",QVariant("Monospace,10,-1,5,50,0,0,0,0,0")).toString());
	this->blinkCursor=this->newprefs.addPrefSavedValue("term/Blink Cursor",QVariant(false)).toBool();
	this->confirmMLPaste=this->newprefs.addPrefSavedValue("term/Confirm Paste",QVariant(false)).toBool();
	this->closeTabOnExit=this->newprefs.addPrefSavedValue("term/Close Tab On Exit",QVariant(false)).toBool();

	QIcon::setThemeSearchPaths(QStringList()<<QString("%1/usr/share/icons").arg(getenv("APPDIR"))<<QString("/usr/share/icons")<<QString("%1/.icons").arg(getenv("HOME")) <<QString("%1/icons").arg(this->realDataDir) );
	QIcon::setFallbackSearchPaths(QStringList()<<QString("%1/usr/share/icons").arg(getenv("APPDIR"))<<QString("/usr/share/icons")<<QString("%1/.icons").arg(getenv("HOME"))  <<QString("%1/icons").arg(this->realDataDir));
	QIcon::setFallbackThemeName("kkterminalqticons");

	this->buildMainGui();
	if(prefs.contains("app/geometry")==true)
		this->mainWindow->restoreGeometry(prefs.value("app/geometry").toByteArray());
	else
		this->mainWindow->setGeometry(100,100,800,400);

	this->mainWindow->setWindowIcon(QIcon(QString("%1/usr/share/pixmaps/KKTerminalQT.png").arg(getenv("APPDIR")))); 

	this->mainWindow->show();
	this->doTimer();
}

void KKTerminalQTClass::writeExitData(void)
{
	QSettings	prefs;

	if(this->forcedGeom==true)
		return;

	prefs.setValue("app/geometry",this->mainWindow->saveGeometry());
}

void KKTerminalQTClass::setTitles(QTermWidget *t)
{
	QString	tabtxt;
	int		index;

	index=this->mainNotebook->currentIndex();
	this->mainWindow->setWindowTitle(t->workingDirectory());
	tabtxt=QDir(t->workingDirectory()).dirName();
	if(tabtxt.isEmpty()==true)
		tabtxt="/";
	this->mainNotebook->setTabText(index,tabtxt);
}

