#include "PressurePipeDialog.h"
#include "ScanCurveWidget.h"
#include "MainWindow/MainWindow.h"
#include "PythonModule/PyAgent.h"

#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QTabWidget>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QDir>
#include <QCoreApplication>
#include <QApplication>

PressurePipeDialog::PressurePipeDialog(GUI::MainWindow* m, QWidget* parent)
	: QDialog(parent), _mainWindow(m)
{
	setWindowTitle(tr("压力管道应力分析"));
	resize(520, 620);

	_riSpin = new QDoubleSpinBox(this);
	_riSpin->setRange(1.0, 1.0e6);
	_riSpin->setValue(50.0);
	_riSpin->setDecimals(2);
	_riSpin->setSuffix(" mm");

	_roSpin = new QDoubleSpinBox(this);
	_roSpin->setRange(1.0, 1.0e6);
	_roSpin->setValue(60.0);
	_roSpin->setDecimals(2);
	_roSpin->setSuffix(" mm");

	_lenSpin = new QDoubleSpinBox(this);
	_lenSpin->setRange(1.0, 1.0e6);
	_lenSpin->setValue(300.0);
	_lenSpin->setDecimals(2);
	_lenSpin->setSuffix(" mm");

	_eSpin = new QDoubleSpinBox(this);
	_eSpin->setRange(1.0, 1.0e12);
	_eSpin->setValue(200000.0);
	_eSpin->setDecimals(0);
	_eSpin->setSuffix(" MPa");

	_nuSpin = new QDoubleSpinBox(this);
	_nuSpin->setRange(0.0, 0.49);
	_nuSpin->setValue(0.30);
	_nuSpin->setDecimals(3);
	_nuSpin->setSingleStep(0.01);

	_pSpin = new QDoubleSpinBox(this);
	_pSpin->setRange(0.0, 1.0e6);
	_pSpin->setValue(10.0);
	_pSpin->setDecimals(2);
	_pSpin->setSuffix(" MPa");

	auto* geomGroup = new QGroupBox(tr("几何参数"), this);
	auto* geomForm = new QFormLayout(geomGroup);
	geomForm->addRow(tr("内半径 ri"), _riSpin);
	geomForm->addRow(tr("外半径 ro"), _roSpin);
	geomForm->addRow(tr("长度 L"), _lenSpin);

	auto* matGroup = new QGroupBox(tr("材料与载荷"), this);
	auto* matForm = new QFormLayout(matGroup);
	matForm->addRow(tr("弹性模量 E"), _eSpin);
	matForm->addRow(tr("泊松比 ν"), _nuSpin);
	matForm->addRow(tr("内压 p"), _pSpin);

	auto* solverGroup = new QGroupBox(tr("求解设置"), this);
	_ccxEdit = new QLineEdit(this);
	_ccxEdit->setText(findCCX());
	_ccxEdit->setPlaceholderText(tr("CalculiX 求解器 ccx.exe 路径"));
	_ccxBrowseBtn = new QPushButton(tr("浏览..."), this);
	connect(_ccxBrowseBtn, &QPushButton::clicked, this, &PressurePipeDialog::onBrowseCCX);

	_nrSpin = new QSpinBox(this);
	_nrSpin->setRange(2, 20);
	_nrSpin->setValue(8);
	_nrSpin->setSuffix(tr(" 层"));

	auto* ccxRow = new QHBoxLayout;
	ccxRow->addWidget(_ccxEdit, 1);
	ccxRow->addWidget(_ccxBrowseBtn);

	auto* solverForm = new QFormLayout(solverGroup);
	solverForm->addRow(tr("求解器 ccx.exe"), ccxRow);
	solverForm->addRow(tr("壁厚方向单元数"), _nrSpin);

	auto* genBtn = new QPushButton(tr("生成几何与网格"), this);
	auto* solveBtn = new QPushButton(tr("有限元求解并验证"), this);
	auto* verBtn = new QPushButton(tr("解析解验证"), this);
	auto* scanBtn = new QPushButton(tr("参数扫描"), this);
	auto* reportBtn = new QPushButton(tr("导出报告"), this);
	auto* closeBtn = new QPushButton(tr("关闭"), this);
	connect(genBtn, &QPushButton::clicked, this, &PressurePipeDialog::onGenerate);
	connect(solveBtn, &QPushButton::clicked, this, &PressurePipeDialog::onSolve);
	connect(verBtn, &QPushButton::clicked, this, &PressurePipeDialog::onVerify);
	connect(scanBtn, &QPushButton::clicked, this, &PressurePipeDialog::onScan);
	connect(reportBtn, &QPushButton::clicked, this, &PressurePipeDialog::onReport);
	connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

	auto* btnRow1 = new QHBoxLayout;
	btnRow1->addWidget(genBtn);
	btnRow1->addWidget(solveBtn);
	btnRow1->addWidget(verBtn);

	auto* btnRow2 = new QHBoxLayout;
	btnRow2->addWidget(scanBtn);
	btnRow2->addWidget(reportBtn);
	btnRow2->addStretch();
	btnRow2->addWidget(closeBtn);

	_tabWidget = new QTabWidget(this);

	_resultText = new QTextEdit(this);
	_resultText->setReadOnly(true);
	_resultText->setPlaceholderText(tr("结果将显示在此处。"));

	_scanWidget = new ScanCurveWidget(this);

	_tabWidget->addTab(_resultText, tr("验证结果"));
	_tabWidget->addTab(_scanWidget, tr("参数扫描"));

	auto* mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(geomGroup);
	mainLayout->addWidget(matGroup);
	mainLayout->addWidget(solverGroup);
	mainLayout->addLayout(btnRow1);
	mainLayout->addLayout(btnRow2);
	mainLayout->addWidget(_tabWidget, 1);
}

PressurePipeDialog::~PressurePipeDialog()
{
}

void PressurePipeDialog::onGenerate()
{
	if (_riSpin->value() >= _roSpin->value())
	{
		QMessageBox::warning(this, tr("参数错误"), tr("内半径必须小于外半径。"));
		return;
	}

	QString code = buildScript();
	Py::PythonAgent::getInstance()->submit(code);

	showResult(tr("已提交几何建模与网格剖分命令，几何体将在图形窗口中显示。\n"
				  "网格生成完成后将自动统计节点/单元数……"));

	QTimer::singleShot(1500, this, &PressurePipeDialog::queryMeshInfo);
}

void PressurePipeDialog::onSolve()
{
	if (_riSpin->value() >= _roSpin->value())
	{
		QMessageBox::warning(this, tr("参数错误"), tr("内半径必须小于外半径。"));
		return;
	}

	QString ccx = _ccxEdit->text().trimmed();
	if (ccx.isEmpty() || !QFile::exists(ccx))
	{
		QMessageBox::warning(this, tr("求解器未找到"),
							 tr("请先通过“浏览...”指定 CalculiX 求解器 ccx.exe 的路径。"));
		return;
	}

	showResult(tr("正在调用 CalculiX 有限元求解并对比 Lame 解析解……\n（求解期间界面可能短暂无响应，请稍候）"));
	QApplication::setOverrideCursor(Qt::WaitCursor);

	QString code = buildSolveScript();
	Py::PythonAgent::getInstance()->submit(code);

	QApplication::restoreOverrideCursor();

	QString jsonPath = QDir::temp().filePath("fastcae_pressure_pipe_result.json");
	QFile f(jsonPath);
	if (!f.open(QIODevice::ReadOnly))
	{
		showResult(tr("求解失败：未能读取结果文件。请检查求解器路径与参数。"));
		return;
	}
	QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
	f.close();
	if (!doc.isObject())
	{
		showResult(tr("求解失败：结果文件格式错误。"));
		return;
	}

	QJsonObject o = doc.object();
	_lastResult.valid = true;
	_lastResult.fea_inner = o.value("fea_inner").toDouble();
	_lastResult.lame_inner = o.value("lame_inner").toDouble();
	_lastResult.err_inner = o.value("err_inner").toDouble();
	_lastResult.fea_outer = o.value("fea_outer").toDouble();
	_lastResult.lame_outer = o.value("lame_outer").toDouble();
	_lastResult.err_outer = o.value("err_outer").toDouble();
	_lastResult.max_err = o.value("max_err").toDouble();
	_lastResult.path.clear();
	for (const QJsonValue& v : o.value("path").toArray())
	{
		QJsonArray a = v.toArray();
		if (a.size() == 3)
			_lastResult.path.append({a[0].toDouble(), a[1].toDouble(), a[2].toDouble()});
	}

	int n_r = _nrSpin->value();
	int nodes = 3 * (2 * n_r + 1);   // n_z=1 时 (2*n_r+1)*(2*1+1)
	int cells = n_r;

	QString txt;
	txt += tr("【有限元求解 + 解析解验证】\n\n");
	txt += tr("基准网格（轴对称 CAX8，壁厚方向 %1 层）：\n").arg(n_r);
	txt += tr("  节点数 = %1，单元数 = %2\n\n").arg(nodes).arg(cells);

	txt += tr("内壁环向应力：FEA = %1 MPa，Lame = %2 MPa，相对误差 = %3%\n")
			   .arg(_lastResult.fea_inner, 0, 'f', 4)
			   .arg(_lastResult.lame_inner, 0, 'f', 4)
			   .arg(_lastResult.err_inner * 100, 0, 'f', 3);
	txt += tr("外壁环向应力：FEA = %1 MPa，Lame = %2 MPa，相对误差 = %3%\n")
			   .arg(_lastResult.fea_outer, 0, 'f', 4)
			   .arg(_lastResult.lame_outer, 0, 'f', 4)
			   .arg(_lastResult.err_outer * 100, 0, 'f', 3);
	txt += tr("沿壁厚最大相对误差 = %1%\n\n").arg(_lastResult.max_err * 100, 0, 'f', 3);

	if (_lastResult.max_err < 0.01)
		txt += tr("结论：最大误差 < 1%，数值验证通过。");
	else
		txt += tr("结论：误差超过 1% 限值，请检查网格与载荷设置。");

	showResult(txt);
}

void PressurePipeDialog::onVerify()
{
	double ri = _riSpin->value();
	double ro = _roSpin->value();
	double p = _pSpin->value();
	if (ri >= ro)
	{
		QMessageBox::warning(this, tr("参数错误"), tr("内半径必须小于外半径。"));
		return;
	}

	double ri2 = ri * ri;
	double ro2 = ro * ro;
	double inner = p * (ro2 + ri2) / (ro2 - ri2);
	double outer = 2.0 * p * ri2 / (ro2 - ri2);

	QString txt;
	txt += tr("【Lame 解析解（厚壁圆筒，环向应力）】\n\n");
	txt += tr("内壁 σθ(ri) = %1 MPa\n").arg(inner, 0, 'f', 4);
	txt += tr("外壁 σθ(ro) = %1 MPa\n").arg(outer, 0, 'f', 4);
	showResult(txt);
}

void PressurePipeDialog::onScan()
{
	double ri = _riSpin->value();
	double ro = _roSpin->value();
	double p = _pSpin->value();
	if (ri >= ro)
	{
		QMessageBox::warning(this, tr("参数错误"), tr("内半径必须小于外半径。"));
		return;
	}

	double ri2 = ri * ri;
	double ro2 = ro * ro;
	const int n = 21;
	QVector<double> xs, y1, y2;
	for (int i = 0; i < n; ++i)
	{
		double pp = p * 0.5 + (p * 2.0 - p * 0.5) * i / (n - 1);
		xs.append(pp);
		y1.append(pp * (ro2 + ri2) / (ro2 - ri2));  // 内壁
		y2.append(2.0 * pp * ri2 / (ro2 - ri2));     // 外壁
	}

	_scanWidget->setData(xs, y1, y2,
						 tr("内压 p (MPa)"),
						 tr("环向应力 σθ (MPa)"),
						 tr("内壁 σθ(ri)"),
						 tr("外壁 σθ(ro)"));
	_tabWidget->setCurrentIndex(1);
}

void PressurePipeDialog::onReport()
{
	double ri = _riSpin->value();
	double ro = _roSpin->value();
	double L = _lenSpin->value();
	double E = _eSpin->value();
	double nu = _nuSpin->value();
	double p = _pSpin->value();

	double ri2 = ri * ri;
	double ro2 = ro * ro;
	double lame_in = p * (ro2 + ri2) / (ro2 - ri2);
	double lame_out = 2.0 * p * ri2 / (ro2 - ri2);

	QString md;
	md += "# 压力管道应力分析报告\n\n";
	md += "## 1. 算例参数\n\n";
	md += "| 参数 | 数值 |\n|------|------|\n";
	md += QString("| 内半径 ri | %1 mm |\n").arg(format(ri));
	md += QString("| 外半径 ro | %1 mm |\n").arg(format(ro));
	md += QString("| 长度 L | %1 mm |\n").arg(format(L));
	md += QString("| 弹性模量 E | %1 MPa |\n").arg(format(E));
	md += QString("| 泊松比 ν | %1 |\n").arg(format(nu));
	md += QString("| 内压 p | %1 MPa |\n\n").arg(format(p));

	md += "## 2. Lame 解析解\n\n";
	md += QString("- 内壁环向应力 σθ(ri) = %1 MPa\n").arg(lame_in, 0, 'f', 4);
	md += QString("- 外壁环向应力 σθ(ro) = %1 MPa\n\n").arg(lame_out, 0, 'f', 4);

	if (_lastResult.valid)
	{
		md += "## 3. 有限元验证结果（CalculiX）\n\n";
		md += "| 位置 | FEA (MPa) | Lame (MPa) | 相对误差 |\n|------|-----------|------------|----------|\n";
		md += QString("| 内壁 | %1 | %2 | %3% |\n")
				  .arg(_lastResult.fea_inner, 0, 'f', 4)
				  .arg(_lastResult.lame_inner, 0, 'f', 4)
				  .arg(_lastResult.err_inner * 100, 0, 'f', 3);
		md += QString("| 外壁 | %1 | %2 | %3% |\n\n")
				  .arg(_lastResult.fea_outer, 0, 'f', 4)
				  .arg(_lastResult.lame_outer, 0, 'f', 4)
				  .arg(_lastResult.err_outer * 100, 0, 'f', 3);

		md += "## 4. 沿壁厚环向应力分布\n\n";
		md += "| r (mm) | FEA (MPa) | Lame (MPa) | 相对误差 |\n|--------|-----------|------------|----------|\n";
		for (const QVector<double>& row : _lastResult.path)
		{
			double r = row[0], fea = row[1], lame = row[2];
			double err = (lame != 0.0) ? (fea - lame) / lame * 100 : 0.0;
			md += QString("| %1 | %2 | %3 | %4% |\n")
					  .arg(r, 0, 'f', 2)
					  .arg(fea, 0, 'f', 4)
					  .arg(lame, 0, 'f', 4)
					  .arg(err, 0, 'f', 3);
		}
		md += "\n## 5. 结论\n\n";
		md += QString("沿壁厚最大相对误差 %1%，").arg(_lastResult.max_err * 100, 0, 'f', 3);
		md += (_lastResult.max_err < 0.01)
				  ? "数值验证通过。\n"
				  : "超过 1% 限值，需检查网格与载荷设置。\n";
	}
	else
	{
		md += "## 3. 结论\n\n";
		md += "已给出 Lame 解析解。请执行“有限元求解并验证”后再导出包含 FEA 对比的完整报告。\n";
	}

	QString defaultName = QDir::homePath() + "/压力管道应力分析报告.md";
	QString fileName = QFileDialog::getSaveFileName(this, tr("导出报告"), defaultName,
													tr("Markdown 文件 (*.md);;文本文件 (*.txt)"));
	if (fileName.isEmpty())
		return;

	QFile f(fileName);
	if (f.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		f.write(md.toUtf8());
		f.close();
		QMessageBox::information(this, tr("导出成功"), tr("报告已导出到：\n%1").arg(fileName));
	}
	else
	{
		QMessageBox::warning(this, tr("导出失败"), tr("无法写入文件：%1").arg(fileName));
	}
}

void PressurePipeDialog::onBrowseCCX()
{
	QString fileName = QFileDialog::getOpenFileName(this, tr("选择 CalculiX 求解器"),
													_ccxEdit->text(),
													tr("可执行文件 (*.exe);;所有文件 (*.*)"));
	if (!fileName.isEmpty())
		_ccxEdit->setText(fileName);
}

void PressurePipeDialog::queryMeshInfo()
{
	QString jsonPath = QDir::temp().filePath("fastcae_mesh_info.json");
	QString code = "import json\n"
				   "info = {\"kernals\": Mesh.getKernalCount(), \"points\": [], \"cells\": []}\n"
				   "for i in range(Mesh.getKernalCount()):\n"
				   "    info[\"points\"].append(Mesh.getPointCount(i))\n"
				   "    info[\"cells\"].append(Mesh.getCellCount(i))\n"
				   "with open(r\"" + pyPath(jsonPath) + "\", \"w\", encoding=\"utf-8\") as f:\n"
				   "    json.dump(info, f)\n";

	Py::PythonAgent::getInstance()->submit(code);

	QFile f(jsonPath);
	if (!f.open(QIODevice::ReadOnly))
		return;
	QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
	f.close();
	if (!doc.isObject())
		return;

	QJsonObject o = doc.object();
	int kernals = o.value("kernals").toInt();
	QJsonArray pts = o.value("points").toArray();
	QJsonArray cls = o.value("cells").toArray();

	int totalPts = 0, totalCls = 0;
	for (const QJsonValue& v : pts) totalPts += v.toInt();
	for (const QJsonValue& v : cls) totalCls += v.toInt();

	if (kernals == 0)
		return;

	QString txt = tr("【软件内网格统计】\n\n");
	txt += tr("网格组件数 = %1\n").arg(kernals);
	txt += tr("节点总数 = %1\n").arg(totalPts);
	txt += tr("单元总数 = %1\n").arg(totalCls);
	txt += tr("\n（生成几何与网格后自动统计）");
	showResult(txt);
}

QString PressurePipeDialog::buildScript() const
{
	QString ri = format(_riSpin->value());
	QString ro = format(_roSpin->value());
	QString len = format(_lenSpin->value());

	QString code;
	code += "outer = CAD.Cylinder()\n";
	code += "outer.setName(\"Pipe_Outer\")\n";
	code += "outer.setLocation(0, 0, 0)\n";
	code += QString("outer.setRadius(%1)\n").arg(ro);
	code += QString("outer.setLength(%1)\n").arg(len);
	code += "outer.setAxis(0, 0, 1)\n";
	code += "outer.create()\n\n";

	code += "inner = CAD.Cylinder()\n";
	code += "inner.setName(\"Pipe_Inner\")\n";
	code += "inner.setLocation(0, 0, 0)\n";
	code += QString("inner.setRadius(%1)\n").arg(ri);
	code += QString("inner.setLength(%1)\n").arg(len);
	code += "inner.setAxis(0, 0, 1)\n";
	code += "inner.create()\n\n";

	code += "booloperation = CAD.BooLOperation()\n";
	code += "booloperation.setBoolType(\"Cut\")\n";
	code += "booloperation.setIndexOfSolid1InGeo(Geometry.getIDOfGeoometrySet(\"Pipe_Outer\"), 0)\n";
	code += "booloperation.setIndexOfSolid2InGeo(Geometry.getIDOfGeoometrySet(\"Pipe_Inner\"), 0)\n";
	code += "booloperation.create()\n\n";

	code += "gmsher = Mesher.Gmsher()\n";
	code += "gmsher.setDim(3)\n";
	code += "gmsher.appendSolid(Geometry.getIDByIndex(0), 0)\n";
	code += "gmsher.setElementType(\"Tet\")\n";
	code += "gmsher.setElementOrder(2)\n";
	code += "gmsher.setMethod(1)\n";
	code += "gmsher.setSizeFactor(1.0)\n";
	code += "gmsher.setMinSize(2.0)\n";
	code += "gmsher.setMaxSize(8.0)\n";
	code += "gmsher.setMeshID(1)\n";
	code += "gmsher.startGenerationThread()\n";

	return code;
}

QString PressurePipeDialog::buildSolveScript() const
{
	QString ri = format(_riSpin->value());
	QString ro = format(_roSpin->value());
	QString len = format(_lenSpin->value());
	QString e = format(_eSpin->value());
	QString nu = format(_nuSpin->value());
	QString p = format(_pSpin->value());
	int n_r = _nrSpin->value();
	QString ccx = pyPath(_ccxEdit->text().trimmed());
	QString jsonPath = pyPath(QDir::temp().filePath("fastcae_pressure_pipe_result.json"));

	QString code;
	code += "import json\n";
	code += QString("res = verifier.verify(%1, %2, %3, %4, %5, %6, n_r=%7, ccx_exe=r\"%8\")\n")
				.arg(ri).arg(ro).arg(len).arg(e).arg(nu).arg(p).arg(n_r).arg(ccx);
	code += "out = {\n";
	code += "  \"fea_inner\": res[\"fea_inner\"],\n";
	code += "  \"lame_inner\": res[\"lame_inner\"],\n";
	code += "  \"err_inner\": res[\"err_inner\"],\n";
	code += "  \"fea_outer\": res[\"fea_outer\"],\n";
	code += "  \"lame_outer\": res[\"lame_outer\"],\n";
	code += "  \"err_outer\": res[\"err_outer\"],\n";
	code += "  \"max_err\": res[\"max_err\"],\n";
	code += "  \"path\": [[r, fea, lame] for r, fea, lame in res[\"path\"]],\n";
	code += "}\n";
	code += QString("with open(r\"%1\", \"w\", encoding=\"utf-8\") as f:\n").arg(jsonPath);
	code += "    json.dump(out, f)\n";

	return code;
}

QString PressurePipeDialog::findCCX() const
{
	QString dir = QCoreApplication::applicationDirPath();
	for (int i = 0; i < 6; ++i)
	{
		QString p1 = dir + "/pressure_pipe/bin/ccx.exe";
		if (QFile::exists(p1))
			return QDir::toNativeSeparators(p1);
		QString p2 = dir + "/bin/ccx.exe";
		if (QFile::exists(p2))
			return QDir::toNativeSeparators(p2);
		QDir d(dir);
		if (!d.cdUp())
			break;
		dir = d.absolutePath();
	}
	return QString();
}

QString PressurePipeDialog::pyPath(const QString& p) const
{
	QString s = p;
	s.replace('\\', '/');
	return s;
}

QString PressurePipeDialog::format(double v) const
{
	QString s = QString::number(v, 'f', 6);
	while (s.contains('.') && s.endsWith('0'))
		s.chop(1);
	if (s.endsWith('.'))
		s.chop(1);
	return s;
}

void PressurePipeDialog::showResult(const QString& text)
{
	_resultText->setPlainText(text);
	_tabWidget->setCurrentIndex(0);
}
