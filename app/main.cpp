#include <QtWidgets>
#include <QSvgRenderer>
#include <QSvgGenerator>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include "PlotCompatibility.hpp"
#include <QPdfWriter>
#include <QFile>
#include <QProcess>
#include <QTimer>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <map>
#include "DataLoader.hpp"
#include "DataProcessor.hpp"
#include "Statistics.hpp"
#include "ExtendedStats.hpp"
#include "Histogram.hpp"
#include "KDEPlot.hpp"
#include "CountPlot.hpp"
#include "Renderer.hpp"
#include "StudioTheme.hpp"

class Plot : public QWidget {
public:
 QString kind="Histogram", title="Distribution", xl="Value", yl="Frequency", warning; QStringList xLabels;
 QColor ink="#168bc5"; QVector<QPointF> pts; QVector<QPair<QString,double>> bars;
 QVector<double> values; dvstudio::Dataset dataset; QByteArray svg; int bins=10; bool grid=true;
 std::vector<HistogramBin> histogramBins; HistogramMode histogramMode=HistogramMode::Frequency; bool histogramBoundaries=true;
 double zoom=1; QPointF pan; QPoint last;
 Plot(){setMinimumSize(400,300);setMouseTracking(true);}
 void paintEvent(QPaintEvent*) override {QPainter p(this);draw(p,rect());}
 void wheelEvent(QWheelEvent* e) override {zoom=std::clamp(zoom*(e->angleDelta().y()>0?1.15:1/1.15),.5,8.);update();}
 void mousePressEvent(QMouseEvent* e) override {last=e->pos();}
 void mouseMoveEvent(QMouseEvent* e) override {
  if(e->buttons()&Qt::LeftButton){pan+=e->pos()-last;last=e->pos();QToolTip::hideText();update();return;}
  if(kind=="Histogram"&&!histogramBins.empty()&&width()>0&&height()>0){
   const QPointF center=QPointF(rect().center())+pan;
   const QPointF original=(QPointF(e->pos())-center)/zoom+QPointF(rect().center());
   const double sx=(original.x()-rect().left())/rect().width()*800.0;
   const double sy=(original.y()-rect().top())/rect().height()*500.0;
   const double left=70.0,right=770.0,top=55.0,bottom=430.0;
   if(sx>=left&&sx<=right&&sy>=top&&sy<=bottom){
    const double minEdge=histogramBins.front().lower(),maxEdge=histogramBins.back().upper();
    const double value=minEdge+(sx-left)/(right-left)*(maxEdge-minEdge);
    for(std::size_t i=0;i<histogramBins.size();++i){
     const auto& bin=histogramBins[i];const bool finalClass=i+1==histogramBins.size();
     if(value>=bin.lower()&&(value<bin.upper()||(finalClass&&value<=bin.upper()))){
      const QString tip=QString("Class boundaries: [%1, %2%3\nClass width: %4\nFrequency: %5\nFrequency density: %6\nRelative frequency: %7\nRelative frequency density: %8")
       .arg(QString::number(bin.lower(),'g',6)).arg(QString::number(bin.upper(),'g',6))
       .arg(finalClass?"]":")").arg(QString::number(bin.width(),'g',6))
       .arg(qulonglong(bin.count())).arg(QString::number(bin.frequencyDensity(),'g',6))
       .arg(QString::number(bin.relativeFrequency(),'g',6))
       .arg(QString::number(bin.relativeFrequencyDensity(),'g',6));
      setToolTip(tip);QToolTip::showText(e->globalPos(),tip,this);return;
     }
    }
   }
   QToolTip::hideText();setToolTip(QString());
  }else setToolTip(QString("Drag to pan; wheel to zoom"));
 }
 void draw(QPainter& p,QRectF area) {
  const bool dark=qApp->property("dark").toBool();
  const QColor canvas=dark?QColor("#0b1220"):QColor("#ffffff");
  const QColor textColor=dark?QColor("#e6eef8"):QColor("#172b40");
  const QColor axisColor=dark?QColor("#91a4bb"):QColor("#334155");
  const QColor gridColor=dark?QColor("#26364d"):QColor("#dce4eb");
  p.save();
  p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(area,canvas);
  p.translate(area.center()+pan);
  p.scale(zoom,zoom);
  p.translate(-area.center());
  if(!warning.isEmpty()){
   p.setPen(axisColor);
   p.drawText(area.adjusted(40,40,-40,-40),Qt::AlignCenter|Qt::TextWordWrap,warning);
   p.restore();
   return;
  }
  if(dvstudio::isAdvanced(kind)){
   dvstudio::draw(p,area,kind,dataset,ink,bins,title);
   p.restore();
   return;
  }
  if(!svg.isEmpty()){
   QByteArray themedSvg=svg;
   themedSvg.replace("fill=\"white\"",QByteArray("fill=\"")+canvas.name().toUtf8()+"\"");
   themedSvg.replace("fill=\"black\"",QByteArray("fill=\"")+textColor.name().toUtf8()+"\"");
   themedSvg.replace("stroke=\"black\"",QByteArray("stroke=\"")+axisColor.name().toUtf8()+"\"");
   themedSvg.replace("stroke=\"#dce4eb\"",QByteArray("stroke=\"")+gridColor.name().toUtf8()+"\"");
   themedSvg.replace("fill=\"steelblue\"",QByteArray("fill=\"")+ink.name().toUtf8()+"\"");
   themedSvg.replace("fill=\"seagreen\"",QByteArray("fill=\"")+ink.name().toUtf8()+"\"");
   themedSvg.replace("stroke=\"darkorange\"","stroke=\"#f59e0b\"");
   themedSvg.replace("<text",QByteArray("<text fill=\"")+textColor.name().toUtf8()+"\"");
   QSvgRenderer renderer(themedSvg);
   renderer.render(&p,area);
   p.restore();
   return;
  }
  QRectF a=area.adjusted(65,45,-30,-55);
  p.setPen(textColor);
  p.drawText(QRectF(area.left(),area.top()+8,area.width(),30),Qt::AlignCenter,title);
  if(kind=="Pie"||kind=="Donut"){
   double sum=0;for(auto b:bars)sum+=b.second;
   double start=0;
   QRectF circle(a.center().x()-a.height()*.4,a.top()+a.height()*.1,a.height()*.8,a.height()*.8);
   int i=0;
   for(auto b:bars){
    double span=sum?360*b.second/sum:0;
    p.setBrush(QColor::fromHsv((i*67+195)%360,170,210));
    p.setPen(canvas);
    p.drawPie(circle,int(start*16),int(span*16));
    p.setPen(textColor);
    p.drawText(QPointF(a.left(),a.top()+15+i*17),b.first+" "+QString::number(b.second));
    start+=span;++i;
   }
   if(kind=="Donut"){
    p.setBrush(canvas);p.setPen(Qt::NoPen);
    p.drawEllipse(circle.adjusted(circle.width()*.3,circle.height()*.3,-circle.width()*.3,-circle.height()*.3));
   }
   p.restore();return;
  }
  if(pts.isEmpty()&&bars.isEmpty()&&values.isEmpty()){
   p.setPen(axisColor);p.drawText(a,Qt::AlignCenter,"No valid observations for this plot");p.restore();return;
  }
  double xmin=0,xmax=1,ymin=0,ymax=1;
  if(!pts.isEmpty()){xmin=xmax=pts[0].x();ymin=ymax=pts[0].y();for(auto q:pts){xmin=std::min(xmin,q.x());xmax=std::max(xmax,q.x());ymin=std::min(ymin,q.y());ymax=std::max(ymax,q.y());}}
  if(!bars.isEmpty()){xmin=0;xmax=bars.size();ymin=0;ymax=1;for(auto b:bars){ymax=std::max(ymax,b.second);ymin=std::min(ymin,b.second);}}
  if(kind=="Box"){xmin=0;xmax=1;ymin=*std::min_element(values.begin(),values.end());ymax=*std::max_element(values.begin(),values.end());}
  if(kind=="Area"){ymin=std::min(ymin,0.);ymax=std::max(ymax,0.);}
  if(xmin==xmax){xmin-=.5;xmax+=.5;}if(ymin==ymax){ymin-=.5;ymax+=.5;}
  auto X=[&](double x){return a.left()+(x-xmin)/(xmax-xmin)*a.width();};
  auto Y=[&](double y){return a.bottom()-(y-ymin)/(ymax-ymin)*a.height();};
  for(int i=0;i<=5;++i){
   double t=i/5.;p.setPen(gridColor);
   if(grid){p.drawLine(QPointF(a.left(),Y(ymin+t*(ymax-ymin))),QPointF(a.right(),Y(ymin+t*(ymax-ymin))));p.drawLine(QPointF(X(xmin+t*(xmax-xmin)),a.top()),QPointF(X(xmin+t*(xmax-xmin)),a.bottom()));}
   p.setPen(axisColor);
   p.drawText(QRectF(a.left()-60,Y(ymin+t*(ymax-ymin))-9,55,18),Qt::AlignRight,QString::number(ymin+t*(ymax-ymin),'g',4));
   if(bars.isEmpty()&&xLabels.isEmpty())p.drawText(QRectF(X(xmin+t*(xmax-xmin))-28,a.bottom()+5,56,18),Qt::AlignCenter,QString::number(xmin+t*(xmax-xmin),'g',4));
  }
  if(!xLabels.isEmpty()){p.setPen(axisColor);for(int i=0;i<xLabels.size();++i)if(i+1>=xmin&&i+1<=xmax&&!xLabels[i].isEmpty()&&(a.width()>650||i%2==0))p.drawText(QRectF(X(i+1)-28,a.bottom()+5,56,18),Qt::AlignCenter,xLabels[i]);}
  p.setPen(axisColor);
  p.drawLine(a.bottomLeft(),a.bottomRight());p.drawLine(a.bottomLeft(),a.topLeft());
  p.drawText(QRectF(a.left(),a.bottom()+28,a.width(),22),Qt::AlignCenter,xl);
  p.save();p.translate(area.left()+13,a.center().y());p.rotate(-90);p.drawText(QRectF(-a.height()/2,-10,a.height(),20),Qt::AlignCenter,yl);p.restore();
  p.setPen(QPen(ink,1.7));QColor fill=ink;fill.setAlpha(75);p.setBrush(fill);
  if(!bars.isEmpty()){for(int i=0;i<bars.size();++i){p.drawRect(QRectF(QPointF(X(i+.12),Y(bars[i].second)),QPointF(X(i+.88),Y(0))).normalized());if(bars.size()<=15)p.drawText(QRectF(X(i),a.bottom()+4,a.width()/bars.size(),22),Qt::AlignCenter,bars[i].first.left(12));}}
  else if(kind=="Box"){auto z=dv::box(std::vector<double>(values.begin(),values.end()));double x=X(.5),w=a.width()*.18;p.drawLine(QPointF(x,Y(z.low)),QPointF(x,Y(z.high)));p.drawRect(QRectF(QPointF(x-w,Y(z.q3)),QPointF(x+w,Y(z.q1))));p.drawLine(QPointF(x-w,Y(z.median)),QPointF(x+w,Y(z.median)));for(double y:z.outliers)p.drawEllipse(QPointF(x,Y(y)),3,3);}
  else if(kind=="Scatter"||kind=="Regression"){for(auto q:pts)p.drawEllipse(QPointF(X(q.x()),Y(q.y())),3,3);if(kind=="Regression"){std::vector<double>x,y;for(auto q:pts){x.push_back(q.x());y.push_back(q.y());}auto f=dv::regression(x,y);p.setPen(QPen(QColor("#f59e0b"),2));p.drawLine(QPointF(X(xmin),Y(f.intercept+f.slope*xmin)),QPointF(X(xmax),Y(f.intercept+f.slope*xmax)));}}
  else{QPainterPath path;path.moveTo(X(pts[0].x()),Y(pts[0].y()));for(int i=1;i<pts.size();++i){if(kind=="ECDF"||kind=="Step")path.lineTo(X(pts[i].x()),Y(pts[i-1].y()));path.lineTo(X(pts[i].x()),Y(pts[i].y()));}if(kind=="Area"){path.lineTo(X(pts.last().x()),Y(0));path.lineTo(X(pts.first().x()),Y(0));path.closeSubpath();p.drawPath(path);}else{p.setBrush(Qt::NoBrush);p.drawPath(path);}}
  p.restore();
 }
};
class Studio:public QMainWindow{
 QTableWidget *table,*frequencyTable; QComboBox *type,*xc,*yc,*zc,*histMode; QSpinBox *bins; QLabel *summary,*compat,*xRole,*yRole,*zRole,*binRole,*classWidthInfo; QCheckBox *gridControl,*histBoundaries,*histTableToggle; QWidget *histOptionsPanel; QLineEdit *title; Plot *plot; bool loading=false;
public:
 Studio(){
  setWindowTitle("Dataviz Studio");
  setWindowIcon(QIcon(":/dataviz/icon.svg"));
  resize(1380,860);
  setMinimumSize(1080,700);

  auto root=new QWidget;
  root->setObjectName("appRoot");
  setCentralWidget(root);
  auto outer=new QVBoxLayout(root);
  outer->setContentsMargins(18,14,18,12);
  outer->setSpacing(12);

  auto masthead=new QHBoxLayout;
  masthead->setSpacing(12);
  auto logo=new QLabel;
  logo->setFixedSize(46,46);
  logo->setPixmap(QIcon(":/dataviz/icon.svg").pixmap(46,46));
  masthead->addWidget(logo);
  auto brandText=new QVBoxLayout;
  brandText->setSpacing(0);
  auto brandTitle=new QLabel("Dataviz Studio");
  brandTitle->setObjectName("brandTitle");
  auto brandSubtitle=new QLabel("Explore data. Understand patterns. Tell the story.");
  brandSubtitle->setObjectName("brandSubtitle");
  brandText->addWidget(brandTitle);
  brandText->addWidget(brandSubtitle);
  masthead->addLayout(brandText);
  masthead->addStretch();
  auto brandMeta=new QLabel("STATISTICAL WORKBENCH");
  brandMeta->setObjectName("brandMeta");
  masthead->addWidget(brandMeta);
  outer->addLayout(masthead);

  auto toolbar=new QHBoxLayout;
  toolbar->setSpacing(7);
  outer->addLayout(toolbar);
  auto button=[&](QString name,auto fn){
   auto b=new QPushButton(name);
   b->setCursor(Qt::PointingHandCursor);
   if(name=="Open CSV")b->setObjectName("primaryAction");
   toolbar->addWidget(b);
   connect(b,&QPushButton::clicked,this,fn);
  };
  button("Open CSV",[&]{auto f=QFileDialog::getOpenFileName(this,"Open dataset",{},"CSV (*.csv);;All files (*)");if(!f.isEmpty())load(f);});
  button("Save CSV",[&]{save();});
  button("Add row",[&]{table->insertRow(table->rowCount());});
  button("Delete row",[&]{if(table->currentRow()>=0){table->removeRow(table->currentRow());refresh();}});
  button("Open project",[&]{project(false);});
  button("Save project",[&]{project(true);});
  button("Export",[&]{exportPlot();});
  button("Reset view",[&]{plot->zoom=1;plot->pan={};plot->update();});
  button("Updates",[&]{checkUpdates(false);});
  button("Theme",[&]{applyTheme(!qApp->property("dark").toBool());});
  toolbar->addStretch();

  auto split=new QSplitter;
  split->setChildrenCollapsible(false);
  split->setHandleWidth(8);
  outer->addWidget(split,1);

  auto left=new QWidget;
  left->setObjectName("surfacePanel");
  auto l=new QVBoxLayout(left);
  l->setContentsMargins(16,16,16,16);
  l->setSpacing(10);
  auto datasetHeading=new QLabel("DATASET");
  datasetHeading->setObjectName("sectionTitle");
  l->addWidget(datasetHeading);
  table=new QTableWidget;
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
  table->verticalHeader()->hide();
  table->setAlternatingRowColors(true);
  table->setShowGrid(false);
  l->addWidget(table,1);
  summary=new QLabel;
  summary->setObjectName("summaryText");
  summary->setWordWrap(true);
  summary->setMaximumHeight(100);
  l->addWidget(summary);
  split->addWidget(left);

  auto right=new QWidget;
  right->setObjectName("surfacePanel");
  auto rr=new QVBoxLayout(right);
  rr->setContentsMargins(16,16,16,16);
  rr->setSpacing(10);
  auto workspaceHeading=new QLabel("PLOT WORKSPACE");
  workspaceHeading->setObjectName("sectionTitle");
  rr->addWidget(workspaceHeading);

  auto form=new QHBoxLayout;
  form->setSpacing(8);
  type=new QComboBox;
  type->addItems({"Histogram","Count","KDE","Line","Scatter","Bar","Pie","Donut","Box","ECDF","Area","Step","Regression"});
  type->addItems(dvstudio::names());
  type->setMaxVisibleItems(12);
  xc=new QComboBox;yc=new QComboBox;zc=new QComboBox;
  bins=new QSpinBox;bins->setRange(1,200);bins->setValue(10);
  type->setFixedWidth(175);xc->setFixedWidth(145);yc->setFixedWidth(145);zc->setFixedWidth(145);bins->setFixedWidth(72);
  auto plotRole=new QLabel("Plot");plotRole->setFixedWidth(32);
  xRole=new QLabel("X");xRole->setFixedWidth(34);
  yRole=new QLabel("Y");yRole->setFixedWidth(34);
  zRole=new QLabel("Group/Z");zRole->setFixedWidth(52);
  binRole=new QLabel("Bins");binRole->setFixedWidth(30);
  for(auto w:QList<QWidget*>{plotRole,type,xRole,xc,yRole,yc,zRole,zc,binRole,bins})form->addWidget(w);
  form->addStretch(1);
  rr->addLayout(form);

  histOptionsPanel=new QWidget;
  auto histOptions=new QHBoxLayout(histOptionsPanel);
  histOptions->setContentsMargins(0,0,0,0);
  histOptions->setSpacing(10);
  histOptions->addWidget(new QLabel("Histogram mode"));
  histMode=new QComboBox;
  histMode->addItems({"Frequency","Frequency density","Relative frequency"});
  histMode->setFixedWidth(190);
  histOptions->addWidget(histMode);
  histBoundaries=new QCheckBox("Show class boundaries");
  histBoundaries->setChecked(true);
  histOptions->addWidget(histBoundaries);
  histTableToggle=new QCheckBox("Frequency table");
  histTableToggle->setChecked(true);
  histOptions->addWidget(histTableToggle);
  classWidthInfo=new QLabel("Class width: automatic (range ÷ bins)");
  histOptions->addWidget(classWidthInfo);
  histOptions->addStretch(1);
  rr->addWidget(histOptionsPanel);

  compat=new QLabel;
  compat->setObjectName("compatibility");
  compat->setWordWrap(true);
  rr->addWidget(compat);
  auto props=new QHBoxLayout;
  title=new QLineEdit;
  title->setPlaceholderText("Custom plot title");
  props->addWidget(title,1);
  auto color=new QPushButton("Color");
  props->addWidget(color);
  auto grid=new QCheckBox("Grid");
  gridControl=grid;
  grid->setChecked(true);
  props->addWidget(grid);
  rr->addLayout(props);

  plot=new Plot;
  plot->setObjectName("plotSurface");
  plot->setAttribute(Qt::WA_StyledBackground,true);
  rr->addWidget(plot,1);

  frequencyTable=new QTableWidget;
  frequencyTable->setColumnCount(7);
  frequencyTable->setHorizontalHeaderLabels({"Lower CB","Upper CB","Width","Frequency","Freq. density","Rel. frequency","Rel. freq. density"});
  frequencyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  frequencyTable->verticalHeader()->hide();
  frequencyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  frequencyTable->setSelectionMode(QAbstractItemView::NoSelection);
  frequencyTable->setAlternatingRowColors(true);
  frequencyTable->setShowGrid(false);
  frequencyTable->setMaximumHeight(155);
  frequencyTable->setMinimumHeight(105);
  rr->addWidget(frequencyTable);
  split->addWidget(right);
  split->setSizes({390,950});

  connect(color,&QPushButton::clicked,this,[&]{auto c=QColorDialog::getColor(plot->ink,this);if(c.isValid()){plot->ink=c;refresh();}});
  connect(grid,&QCheckBox::toggled,this,[&](bool b){plot->grid=b;refresh();});
  connect(type,&QComboBox::currentIndexChanged,this,[&]{autoSelect();refresh();});
  for(auto c:{xc,yc,zc})connect(c,&QComboBox::currentIndexChanged,this,[&]{refresh();});
  connect(bins,&QSpinBox::valueChanged,this,[&]{refresh();});
  connect(histMode,&QComboBox::currentIndexChanged,this,[&]{refresh();});
  connect(histBoundaries,&QCheckBox::toggled,this,[&]{refresh();});
  connect(histTableToggle,&QCheckBox::toggled,this,[&]{frequencyTable->setVisible(histTableToggle->isChecked()&&type->currentText()=="Histogram");});
  connect(title,&QLineEdit::textChanged,this,[&]{refresh();});
  connect(table,&QTableWidget::cellChanged,this,[&]{refresh();});
  statusBar()->showMessage("Open a CSV file or edit the sample dataset");
  statusBar()->setSizeGripEnabled(false);
  applyTheme(false);
  populate({{"Hours","Marks","Group"},{"1","42","A"},{"2","55","B"},{"3","62","A"},{"4","75","B"},{"5","88","A"},{"6","91","B"}});
 }
 void applyTheme(bool dark){
  qApp->setProperty("dark",dark);
  qApp->setPalette(dvstudio::ui::palette(dark));
  qApp->setStyleSheet(dvstudio::ui::styleSheet(dark));
  if(plot)plot->update();
 }
 void populate(const DataLoader::Table& rows){if(rows.empty())return;loading=true;table->clear();table->setColumnCount(int(rows[0].size()));table->setRowCount(int(rows.size()-1));xc->clear();yc->clear();zc->clear();zc->addItem("None");for(int j=0;j<table->columnCount();++j){auto h=QString::fromStdString(rows[0][j]);table->setHorizontalHeaderItem(j,new QTableWidgetItem(h));xc->addItem(h);yc->addItem(h);zc->addItem(h);}for(int i=1;i<int(rows.size());++i)for(int j=0;j<table->columnCount()&&j<int(rows[i].size());++j)table->setItem(i-1,j,new QTableWidgetItem(QString::fromStdString(rows[i][j])));yc->setCurrentIndex(std::min(1,yc->count()-1));zc->setCurrentIndex(0);loading=false;autoSelect();refresh();}
 void load(QString f){try{populate(DataLoader::loadCSV(f.toStdString()));}catch(const std::exception&e){QMessageBox::warning(this,"Import",e.what());}}
 QString cell(int i,int j){auto x=table->item(i,j);return x?x->text():QString();}
 dvstudio::Dataset raw(){dvstudio::Dataset d;d.x=xc->currentIndex();d.y=yc->currentIndex();d.z=zc->currentIndex()-1;for(int j=0;j<table->columnCount();++j)d.headers<<table->horizontalHeaderItem(j)->text();for(int i=0;i<table->rowCount();++i){QStringList row;for(int j=0;j<table->columnCount();++j)row<<cell(i,j);d.rows.push_back(row);}return d;}
 void autoSelect(){if(loading)return;auto d=dvstudio::choose(raw(),type->currentText());QSignalBlocker bx(xc),by(yc),bz(zc);xc->setCurrentIndex(d.x);yc->setCurrentIndex(d.y);zc->setCurrentIndex(d.z+1);}
 HistogramMode selectedHistogramMode() const {if(histMode->currentIndex()==1)return HistogramMode::FrequencyDensity;if(histMode->currentIndex()==2)return HistogramMode::RelativeFrequency;return HistogramMode::Frequency;}
 QString histogramAxisLabel() const {if(histMode->currentIndex()==1)return "Frequency density";if(histMode->currentIndex()==2)return "Relative frequency density";return "Frequency";}
 void fillFrequencyTable(const std::vector<HistogramBin>& binsData){
  frequencyTable->setRowCount(int(binsData.size()));
  auto fmt=[](double v){return QString::number(v,'g',6);};
  for(int i=0;i<int(binsData.size());++i){const auto& b=binsData[std::size_t(i)];QStringList cells={fmt(b.lower()),fmt(b.upper()),fmt(b.width()),QString::number(qulonglong(b.count())),fmt(b.frequencyDensity()),fmt(b.relativeFrequency()),fmt(b.relativeFrequencyDensity())};
   QString detail=QString("Class [%1, %2%3 | width %4 | frequency %5 | frequency density %6 | relative frequency %7 | relative frequency density %8").arg(fmt(b.lower())).arg(fmt(b.upper())).arg(i+1==int(binsData.size())?"]":")").arg(fmt(b.width())).arg(qulonglong(b.count())).arg(fmt(b.frequencyDensity())).arg(fmt(b.relativeFrequency())).arg(fmt(b.relativeFrequencyDensity()));
   for(int c=0;c<cells.size();++c){auto item=new QTableWidgetItem(cells[c]);item->setTextAlignment(Qt::AlignCenter);item->setToolTip(detail);frequencyTable->setItem(i,c,item);}
  }
 }
 void refresh(){if(loading||xc->currentIndex()<0)return;statusBar()->showMessage("Ready");plot->pts.clear();plot->bars.clear();plot->values.clear();plot->svg.clear();plot->histogramBins.clear();frequencyTable->setRowCount(0);plot->bins=bins->value();plot->kind=type->currentText();auto rawData=raw();auto k=plot->kind;histOptionsPanel->setVisible(k=="Histogram");frequencyTable->setVisible(k=="Histogram"&&histTableToggle->isChecked());if(k=="Histogram")classWidthInfo->setText("Auto class width: —");bool single=dvstudio::one(k)||k=="Count", matrix=dvstudio::multi(k), triple=dvstudio::triples(k), grouped=dvstudio::grouped(k), optionalGroup=QStringList{"Point plot","Error bar","Confidence interval"}.contains(k);xRole->setText(single?"Variable":dvstudio::categoryValue(k)?"Category":"X");yRole->setText(dvstudio::categoryValue(k)?"Value":"Y");zRole->setText(triple?(k=="Bubble"?"Size":"Z"):"Group");xc->setVisible(!matrix);xRole->setVisible(!matrix);yc->setVisible(!single&&!matrix);yRole->setVisible(!single&&!matrix);zc->setVisible(triple||grouped||optionalGroup);zRole->setVisible(triple||grouped||optionalGroup);bool useBins=QStringList{"Histogram","Hexbin","Heatmap","Density contour"}.contains(k);bins->setVisible(useBins);binRole->setVisible(useBins);gridControl->setEnabled(!dvstudio::isAdvanced(k)&&k!="Pie"&&k!="Donut"&&k!="KDE"&&k!="Count"&&k!="Histogram");if(!(triple||grouped||optionalGroup))rawData.z=-1;plot->warning=dvstudio::requirement(rawData,k);plot->xLabels.clear();plot->dataset=dvstudio::normalized(rawData,k);QStringList profile;for(int j=0;j<rawData.headers.size();++j)profile<<rawData.headers[j]+": "+dvstudio::roleName(dvstudio::role(rawData,j));summary->setText(profile.join(" | "));compat->setText(plot->warning.isEmpty()?"Compatible · "+profile.join(" | "):plot->warning);compat->setStyleSheet(plot->warning.isEmpty()?"color:#168b69":"color:#d97706");for(int i=0;i<type->count();++i){auto name=type->itemText(i);auto candidate=dvstudio::choose(rawData,name);auto why=dvstudio::requirement(candidate,name);type->setItemData(i,why.isEmpty()?QString("SUPPORTED — compatible with suitable variables"):QString("UNSUPPORTED — ")+why,Qt::ToolTipRole);type->setItemData(i,QBrush(why.isEmpty()?QColor("#dff3e8"):QColor("#f1f2f4")),Qt::BackgroundRole);type->setItemData(i,QBrush(why.isEmpty()?QColor("#087443"):QColor("#858d98")),Qt::ForegroundRole);QFont optionFont=type->font();optionFont.setItalic(!why.isEmpty());type->setItemData(i,optionFont,Qt::FontRole);}if(!plot->warning.isEmpty()){statusBar()->showMessage(plot->warning);plot->update();return;}plot->title=title->text().isEmpty()?plot->kind:title->text();plot->xl=plot->dataset.headers.value(plot->dataset.x);plot->yl=yc->currentText();if(dvstudio::paired(k)&&dvstudio::role(rawData,rawData.x)==dvstudio::Role::Month){plot->xLabels={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};plot->xl=xc->currentText();}std::vector<double>x,y;std::vector<std::string> cats;std::map<QString,double> agg;int missing=0;for(int i=0;i<table->rowCount();++i){auto s=rawData.rows[i].value(rawData.x).trimmed();bool ok=false,ok2=false;double a=plot->dataset.rows[i].value(rawData.x).toDouble(&ok),b=cell(i,yc->currentIndex()).toDouble(&ok2);if(!s.isEmpty())cats.push_back(s.toStdString());if(ok&&std::isfinite(a))x.push_back(a);else ++missing;if(ok&&ok2&&std::isfinite(a)&&std::isfinite(b)){plot->pts.push_back({a,b});y.push_back(b);}if(!s.isEmpty()&&ok2&&std::isfinite(b))agg[s]+=b;}
 try{if(k=="Line"||k=="Area"||k=="Step")std::stable_sort(plot->pts.begin(),plot->pts.end(),[](QPointF a,QPointF b){return a.x()<b.x();});if(dvstudio::isAdvanced(k)){}else if(k=="Histogram"){plot->histogramBins=Histogram::build(x,bins->value());plot->histogramMode=selectedHistogramMode();plot->histogramBoundaries=histBoundaries->isChecked();const QString axisLabel=histogramAxisLabel();plot->yl=axisLabel;plot->svg=QByteArray::fromStdString(Renderer::renderHistogram(plot->histogramBins,800,500,plot->title.toStdString(),{},plot->xl.toStdString(),axisLabel.toStdString(),plot->histogramMode,plot->histogramBoundaries));fillFrequencyTable(plot->histogramBins);classWidthInfo->setText(QString("Auto class width: %1").arg(plot->histogramBins.empty()?QString("—"):QString::number(plot->histogramBins.front().width(),'g',6)));}else if(k=="KDE")plot->svg=QByteArray::fromStdString(Renderer::renderKDE(KDEPlot::estimate(x),800,500,plot->title.toStdString(),{},plot->xl.toStdString(),"Density"));else if(k=="Count")plot->svg=QByteArray::fromStdString(Renderer::renderCountPlot(CountPlot::calculate(cats),800,500,plot->title.toStdString(),{},plot->xl.toStdString(),"Count"));else if(k=="Pie"||k=="Donut"||k=="Bar"){plot->pts.clear();QStringList order;for(auto row:rawData.rows){auto s=row.value(rawData.x).trimmed();if(agg.count(s)&&!order.contains(s))order<<s;}if(dvstudio::role(rawData,rawData.x)==dvstudio::Role::Month)std::stable_sort(order.begin(),order.end(),[](QString a,QString b){return dvstudio::month(a)<dvstudio::month(b);});if(dvstudio::role(rawData,rawData.x)==dvstudio::Role::Date)std::stable_sort(order.begin(),order.end(),[](QString a,QString b){return dvstudio::date(a)<dvstudio::date(b);});for(auto s:order)plot->bars.push_back({s,agg[s]});}else if(k=="Box"){plot->pts.clear();dv::validate(x);for(double a:x)plot->values.push_back(a);plot->yl=plot->xl;plot->xl="";}else if(k=="ECDF"){dv::validate(x);std::sort(x.begin(),x.end());plot->pts.clear();for(size_t i=0;i<x.size();++i)plot->pts.push_back({x[i],double(i+1)/x.size()});plot->yl="Cumulative probability";}else if(k=="Regression"){std::vector<double>a,b;for(auto q:plot->pts){a.push_back(q.x());b.push_back(q.y());}auto f=dv::regression(a,b);statusBar()->showMessage(QString("Slope %1 | R² %2 | Pearson r %3").arg(f.slope).arg(f.r2).arg(f.r));}
 if(!x.empty())summary->setText(QString("%1: %2 numeric | %3 missing/non-numeric | %4 zeros\nMean: %5 | Median: %6\nSD: %7 | Q1: %8 | Q3: %9").arg(plot->xl).arg(qulonglong(x.size())).arg(missing).arg(qulonglong(std::count(x.begin(),x.end(),0.0))).arg(Statistics::mean(x)).arg(Statistics::median(x)).arg(Statistics::standardDeviation(x)).arg(dv::quantile(x,.25)).arg(dv::quantile(x,.75)));else summary->setText(QString("Rows: %1 | Categorical column").arg(table->rowCount()));
 if(!plot->svg.isEmpty()){plot->svg.replace("fill=\"seagreen\"","fill=\""+plot->ink.name().toUtf8()+"\"");plot->svg.replace("fill=\"steelblue\"","fill=\""+plot->ink.name().toUtf8()+"\"");plot->svg.replace("stroke=\"darkorange\"","stroke=\""+plot->ink.name().toUtf8()+"\"");}}
 catch(const std::exception&e){plot->pts.clear();plot->bars.clear();plot->values.clear();plot->histogramBins.clear();frequencyTable->setRowCount(0);plot->svg.clear();plot->warning=QString::fromUtf8(e.what());compat->setText(plot->warning);statusBar()->showMessage(e.what());}plot->update();}
 void checkUpdates(bool silent){
#ifdef Q_OS_WIN
 QString dir=QCoreApplication::applicationDirPath();QString script=dir+"/Update-Dataviz.ps1";if(!QFile::exists(script)){if(!silent)QMessageBox::information(this,"Updates","This build has no updater script. Install the latest full package once.");return;}QStringList args={"-NoProfile","-ExecutionPolicy","Bypass","-WindowStyle","Hidden","-File",script,"-InstallDir",dir,"-AppPid",QString::number(QCoreApplication::applicationPid())};if(silent)args<<"-SilentIfCurrent";if(!QProcess::startDetached("powershell.exe",args)&&!silent)QMessageBox::warning(this,"Updates","Unable to start PowerShell updater.");
#else
 if(!silent)QMessageBox::information(this,"Updates","Automatic updates are currently available on Windows only.");
#endif
 }
 void project(bool writing){QString f=writing?QFileDialog::getSaveFileName(this,"Save project",{},"Dataviz (*.dviz)"):QFileDialog::getOpenFileName(this,"Open project",{},"Dataviz (*.dviz)");if(f.isEmpty())return;QFile file(f);if(writing){if(!file.open(QIODevice::WriteOnly))return;QJsonArray rows,head;for(int j=0;j<table->columnCount();++j)head.append(table->horizontalHeaderItem(j)->text());rows.append(head);for(int i=0;i<table->rowCount();++i){QJsonArray row;for(int j=0;j<table->columnCount();++j)row.append(cell(i,j));rows.append(row);}QJsonObject o{{"rows",rows},{"plot",type->currentText()},{"x",xc->currentIndex()},{"y",yc->currentIndex()},{"z",zc->currentIndex()-1},{"bins",bins->value()},{"title",title->text()},{"color",plot->ink.name()},{"histogramMode",histMode->currentIndex()},{"histogramBoundaries",histBoundaries->isChecked()},{"histogramTable",histTableToggle->isChecked()}};file.write(QJsonDocument(o).toJson());}else{if(!file.open(QIODevice::ReadOnly))return;auto o=QJsonDocument::fromJson(file.readAll()).object();DataLoader::Table rows;for(auto v:o["rows"].toArray()){DataLoader::Row row;for(auto c:v.toArray())row.push_back(c.toString().toStdString());rows.push_back(row);}if(rows.empty()){QMessageBox::warning(this,"Project","Invalid project");return;}populate(rows);type->setCurrentText(o["plot"].toString());xc->setCurrentIndex(o["x"].toInt());yc->setCurrentIndex(o["y"].toInt());zc->setCurrentIndex(o["z"].toInt(-1)+1);bins->setValue(o["bins"].toInt(10));histMode->setCurrentIndex(o["histogramMode"].toInt(0));histBoundaries->setChecked(o["histogramBoundaries"].toBool(true));histTableToggle->setChecked(o["histogramTable"].toBool(true));title->setText(o["title"].toString());plot->ink=QColor(o["color"].toString("#168bc5"));refresh();}}
 void save(){auto f=QFileDialog::getSaveFileName(this,"Save CSV",{},"CSV (*.csv)");if(f.isEmpty())return;QFile file(f);if(!file.open(QIODevice::WriteOnly))return;auto quote=[](QString s){s.replace("\"","\"\"");return "\""+s+"\"";};for(int i=-1;i<table->rowCount();++i){QStringList row;for(int j=0;j<table->columnCount();++j)row<<quote(i<0?table->horizontalHeaderItem(j)->text():cell(i,j));file.write((row.join(",")+"\n").toUtf8());}}
 void exportPlot(){if(!plot->warning.isEmpty()){QMessageBox::information(this,"Plot unavailable",plot->warning);return;}auto f=QFileDialog::getSaveFileName(this,"Export plot",{},"PNG (*.png);;PDF (*.pdf);;SVG (*.svg)");if(f.isEmpty())return;if(f.endsWith(".pdf",Qt::CaseInsensitive)){QPdfWriter w(f);w.setResolution(144);QPainter p(&w);plot->draw(p,QRectF(0,0,w.width(),w.height()));}else if(f.endsWith(".svg",Qt::CaseInsensitive)){QSvgGenerator g;g.setFileName(f);g.setSize(QSize(1600,1000));g.setViewBox(QRect(0,0,1600,1000));QPainter p(&g);plot->draw(p,QRectF(0,0,1600,1000));}else{QImage img(1600,1000,QImage::Format_ARGB32);QPainter p(&img);plot->draw(p,img.rect());p.end();img.save(f);}}
};
int main(int argc,char**argv){QApplication app(argc,argv);if(app.arguments().contains("--smoke-test")){if(QIcon(":/dataviz/icon.svg").pixmap(64,64).isNull())return 3;if(!dvstudio::ui::styleSheet(false).contains("surfacePanel")||!dvstudio::ui::styleSheet(true).contains("#0b1220"))return 4;dvstudio::Dataset sales;sales.headers={"Month","Sales"};sales.rows={{"Jan","120"},{"Feb","145"},{"Dec","290"}};sales.x=0;sales.y=1;sales.z=-1;auto hist=dvstudio::choose(sales,"Histogram");if(hist.x!=1||!dvstudio::requirement(hist,"Histogram").isEmpty()||!dvstudio::requirement(sales,"Line").isEmpty()||dvstudio::requirement(sales,"Bubble").isEmpty()||dvstudio::requirement(sales,"Confidence interval").isEmpty()||dvstudio::normalized(sales,"Line").rows[2][0]!="12")return 2;dvstudio::Dataset d;d.headers={"X","Y","Z"};d.rows={{"1","2","3"},{"2","4","5"},{"3","5","6"},{"4","8","7"}};for(auto k:dvstudio::names()){QImage img(800,600,QImage::Format_ARGB32);img.fill(Qt::white);QPainter painter(&img);dvstudio::draw(painter,img.rect(),k,d,QColor("#168bc5"),10,k);painter.end();}return 0;}app.setStyle("Fusion");app.setFont(QFont("Segoe UI",10));app.setWindowIcon(QIcon(":/dataviz/icon.svg"));Studio w;w.show();QTimer::singleShot(2000,&w,[&w]{w.checkUpdates(true);});return app.exec();}
