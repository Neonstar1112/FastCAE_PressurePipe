#ifndef PRESSUREPIPEPLUGIN_H
#define PRESSUREPIPEPLUGIN_H

#include "PluginManager/pluginBase.h"
#include "pluginPressurePipeAPI.h"

class QMenu;
class QAction;

namespace Plugins
{
	class PressurePipePlugin : public PluginBase
	{
		Q_OBJECT
	public:
		explicit PressurePipePlugin(GUI::MainWindow* m);
		~PressurePipePlugin();

		bool install() override;
		bool uninstall() override;

	private slots:
		void onActionTriggered();

	private:
		GUI::MainWindow* _mainWindow{};
		QMenu* _menu{};
		QAction* _action{};
	};
}

extern "C"
{
	void PRESSUREPIPEPLUGINAPI Register(GUI::MainWindow* m, QList<Plugins::PluginBase*>* plugs);
}

#endif
