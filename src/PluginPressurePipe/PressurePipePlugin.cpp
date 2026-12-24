// Beta1（李克滋 / 组长）：FastCAE 插件框架与菜单骨架。
// 只完成 Register 导出、菜单注册和动作响应；点击菜单弹出占位提示。
#include "PressurePipePlugin.h"
#include "MainWindow/MainWindow.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QCoreApplication>
#include <QMessageBox>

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
		QMessageBox::information(
			_mainWindow,
			QObject::tr("压力管道"),
			QObject::tr("压力管道应力分析插件已加载（Beta1：插件框架与菜单骨架）。\n"
						"下一阶段（Beta2）将接入参数对话框。"));
	}
}
