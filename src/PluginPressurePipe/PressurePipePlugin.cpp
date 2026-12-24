// Beta2（陈子杰 / 成员2）：总体设计 + 参数对话框界面。
// 插件骨架接入参数面板；面板按钮暂为占位，具体功能在后续 Beta 阶段接入。
#include "PressurePipePlugin.h"
#include "PressurePipeDialog.h"
#include "MainWindow/MainWindow.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QCoreApplication>

void Register(GUI::MainWindow* m, QList<Plugins::PluginBase*>* plugs)
{
	Plugins::PluginBase* p = new Plugins::PressurePipePlugin(m);
	plugs->append(p);
}

namespace Plugins
{
	PressurePipePlugin::PressurePipePlugin(GUI::MainWindow* m)
		: _mainWindow(m)
	{
		_describe = QCoreApplication::translate("PressurePipePlugin", "PressurePipe", nullptr);
		setType(UserTool);
	}

	PressurePipePlugin::~PressurePipePlugin()
	{
	}

	bool PressurePipePlugin::install()
	{
		_menu = new QMenu(QObject::tr("压力管道"), _mainWindow);
		_action = _menu->addAction(QObject::tr("压力管道应力分析"));
		connect(_action, &QAction::triggered, this, &PressurePipePlugin::onActionTriggered);
		_mainWindow->menuBar()->addMenu(_menu);
		return true;
	}

	bool PressurePipePlugin::uninstall()
	{
		if (_menu != nullptr)
		{
			_mainWindow->menuBar()->removeAction(_menu->menuAction());
			delete _menu;
			_menu = nullptr;
			_action = nullptr;
		}
		return true;
	}

	void PressurePipePlugin::onActionTriggered()
	{
		PressurePipeDialog dlg(_mainWindow);
		dlg.exec();
	}
}
