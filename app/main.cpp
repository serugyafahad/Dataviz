#include <QtWidgets>
#include <QSvgRenderer>
#include <QPdfWriter>
#include <QFile>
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

class Plot : public QWidget {
public:
 QString kind="Histogram", title="Distribution", xl="Value", yl="Frequency";
 QColor ink="#168bc5"; QVector<QPointF> pts; QVector<QPair<QString,double>> bars;
 QVector<double> values; QByteArray svg; int bins=10; bool grid=true;
 double zoom=1; QPointF pan; QPoint last;
 Plot(){setMinimumSize(400,300);setMouseTracking(true);}
 void paintEvent(QPaintEvent*) override {QPainter p(this);draw(p,rect());}
 void wheelEvent(QWheelEvent* e) override {zoom=std::clamp(zoom*(e->angleDelta().y()>0?1.15:1/1.15),.5,8.);update();}
 void mousePressEvent(QMouseEvent* e) override {last=e->pos();}
 void mouseMoveEvent(QMouseEvent* e) override {if(e->buttons()&Qt::LeftButton){pan+=e->pos()-last;last=e->pos();update();}else setToolTip(QString("Drag to pan; wheel to zoom"));}
 void draw(QPainter& p,QRectF area) {
 p.save();p.setRenderHint(QPainter::Antialiasing);p.fillRect(area,Qt::white);
 p.translate(area.center()+pan);p.scale(zoom,zoom);p.translate(-area.center());
 if(!svg.isEmpty()){QSvgRenderer s(svg);s.render(&p,area);p.restore();return;}
 QRectF a=area.adjusted(65,45,-30,-55);p.setPen(QColor("#172b40"));p.drawText(QRectF(area.left(),area.top()+8,area.width(),30),Qt::AlignCenter,title);
 if(kind=="Pie"||kind=="Donut"){double sum=0;for(auto b:bars)sum+=b.second;double start=0;QRectF circle(a.center().x()-a.height()*.4,a.top()+a.height()*.1,a.height()*.8,a.height()*.8);int i=0;for(auto b:bars){double span=sum?360*b.second/sum:0;p.setBrush(QColor::fromHsv((i*67+195)%360,170,210));p.setPen(Qt::white);p.drawPie(circle,int(start*16),int(span*16));p.setPen(Qt::black);p.drawText(QPointF(a.left(),a.top()+15+i*17),b.first+" "+QString::number(b.second));start+=span;++i;}if(kind=="Donut"){p.setBrush(Qt::white);p.setPen(Qt::NoPen);p.drawEllipse(circle.adjusted(circle.width()*.3,circle.height()*.3,-circle.width()*.3,-circle.height()*.3));}p.restore();return;}
 if(pts.isEmpty()&&bars.isEmpty()&&values.isEmpty()){p.drawText(a,Qt::AlignCenter,"Load data to begin");p.restore();return;}
 double xmin=0,xmax=1,ymin=0,ymax=1;
 if(!pts.isEmpty()){xmin=xmax=pts[0].x();ymin=ymax=pts[0].y();for(auto q:pts){xmin=std::min(xmin,q.x());xmax=std::max(xmax,q.x());ymin=std::min(ymin,q.y());ymax=std::max(ymax,q.y());}}
 if(!bars.isEmpty()){xmin=0;xmax=bars.size();ymin=0;ymax=1;for(auto b:bars)ymax=std::max(ymax,b.second);}
 if(kind=="Box"){xmin=0;xmax=1;ymin=*std::min_element(values.begin(),values.end());ymax=*std::max_element(values.begin(),values.end());}
 if(kind=="Area"){ymin=std::min(ymin,0.);ymax=std::max(ymax,0.);}
 if(xmin==xmax){xmin-=.5;xmax+=.5;}if(ymin==ymax){ymin-=.5;ymax+=.5;}
 auto X=[&](double x){return a.left()+(x-xmin)/(xmax-xmin)*a.width();};auto Y=[&](double y){return a.bottom()-(y-ymin)/(ymax-ymin)*a.height();};
 for(int i=0;i<=5;++i){double t=i/5.;p.setPen(QColor("#dce4eb"));if(grid){p.drawLine(QPointF(a.left(),Y(ymin+t*(ymax-ymin))),QPointF(a.right(),Y(ymin+t*(ymax-ymin))));p.drawLine(QPointF(X(xmin+t*(xmax-xmin)),a.top()),QPointF(X(xmin+t*(xmax-xmin)),a.bottom()));}p.setPen(QColor("#334155"));p.drawText(QRectF(a.left()-60,Y(ymin+t*(ymax-ymin))-9,55,18),Qt::AlignRight,QString::number(ymin+t*(ymax-ymin),'g',4));if(bars.isEmpty())p.drawText(QRectF(X(xmin+t*(xmax-xmin))-28,a.bottom()+5,56,18),Qt::AlignCenter,QString::number(xmin+t*(xmax-xmin),'g',4));}
 p.setPen(QColor("#334155"));p.drawLine(a.bottomLeft(),a.bottomRight());p.drawLine(a.bottomLeft(),a.topLeft());p.drawText(QRectF(a.left(),a.bottom()+28,a.width(),22),Qt::AlignCenter,xl);p.save();p.translate(area.left()+13,a.center().y());p.rotate(-90);p.drawText(QRectF(-a.height()/2,-10,a.height(),20),Qt::AlignCenter,yl);p.restore();
 p.setPen(QPen(ink,1.7));QColor fill=ink;fill.setAlpha(75);p.setBrush(fill);
 if(!bars.isEmpty()){for(int i=0;i<bars.size();++i){p.drawRect(QRectF(QPointF(X(i+.12),Y(bars[i].second)),QPointF(X(i+.88),Y(0))));if(bars.size()<=15)p.drawText(QRectF(X(i),a.bottom()+4,a.width()/bars.size(),22),Qt::AlignCenter,bars[i].first.left(12));}}
 else if(kind=="Box"){auto z=dv::box(std::vector<double>(values.begin(),values.end()));double x=X(.5),w=a.width()*.18;p.drawLine(QPointF(x,Y(z.low)),QPointF(x,Y(z.high)));p.drawRect(QRectF(QPointF(x-w,Y(z.q3)),QPointF(x+w,Y(z.q1))));p.drawLine(QPointF(x-w,Y(z.median)),QPointF(x+w,Y(z.median)));for(double y:z.outliers)p.drawEllipse(QPointF(x,Y(y)),3,3);}
 else if(kind=="Scatter"||kind=="Regression"){for(auto q:pts)p.drawEllipse(QPointF(X(q.x()),Y(q.y())),3,3);if(kind=="Regression"){std::vector<double>x,y;for(auto q:pts){x.push_back(q.x());y.push_back(q.y());}auto f=dv::regression(x,y);p.setPen(QPen(QColor("#df8030"),2));p.drawLine(QPointF(X(xmin),Y(f.intercept+f.slope*xmin)),QPointF(X(xmax),Y(f.intercept+f.slope*xmax)));}}
 else{QPainterPath path;path.moveTo(X(pts[0].x()),Y(pts[0].y()));for(int i=1;i<pts.size();++i){if(kind=="ECDF"||kind=="Step")path.lineTo(X(pts[i].x()),Y(pts[i-1].y()));path.lineTo(X(pts[i].x()),Y(pts[i].y()));}if(kind=="Area"){path.lineTo(X(pts.last().x()),Y(0));path.lineTo(X(pts.first().x()),Y(0));path.closeSubpath();p.drawPath(path);}else{p.setBrush(Qt::NoBrush);p.drawPath(path);}}
 p.restore();
 }
};
class Studio:public QMainWindow{
 QTableWidget *table; QComboBox *type,*xc,*yc; QSpinBox *bins; QLabel *summary; QLineEdit *title; Plot *plot; bool loading=false;
public:
 Studio(){setWindowTitle("Dataviz Studio");resize(1250,780);auto root=new QWidget;setCentralWidget(root);auto outer=new QVBoxLayout(root);auto toolbar=new QHBoxLayout;outer->addLayout(toolbar);auto button=[&](QString name,auto fn){auto b=new QPushButton(name);toolbar->addWidget(b);connect(b,&QPushButton::clicked,this,fn);};button("Open CSV",[&]{auto f=QFileDialog::getOpenFileName(this,"Open dataset",{},"CSV (*.csv);;All files (*)");if(!f.isEmpty())load(f);});button("Save CSV",[&]{save();});button("Export",[&]{exportPlot();});button("Reset view",[&]{plot->zoom=1;plot->pan={};plot->update();});button("Theme",[&]{bool dark=qApp->property("dark").toBool();qApp->setProperty("dark",!dark);qApp->setStyleSheet(dark?"":"QWidget{background:#182331;color:#e5edf6} QLineEdit,QComboBox,QSpinBox,QTableWidget{background:#243446} QPushButton{background:#30465d;padding:6px;border-radius:4px} QPushButton:hover{background:#426582}");});toolbar->addStretch();
 auto split=new QSplitter;outer->addWidget(split,1);auto left=new QWidget;auto l=new QVBoxLayout(left);l->addWidget(new QLabel("DATASET"));table=new QTableWidget;table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);l->addWidget(table);summary=new QLabel;summary->setWordWrap(true);l->addWidget(summary);split->addWidget(left);
 auto right=new QWidget;auto rr=new QVBoxLayout(right);auto form=new QHBoxLayout;type=new QComboBox;type->addItems({"Histogram","Count","KDE","Line","Scatter","Bar","Pie","Donut","Box","ECDF","Area","Step","Regression"});xc=new QComboBox;yc=new QComboBox;bins=new QSpinBox;bins->setRange(1,200);bins->setValue(10);for(auto w:QList<QWidget*>{new QLabel("Plot"),type,new QLabel("X"),xc,new QLabel("Y"),yc,new QLabel("Bins"),bins})form->addWidget(w);rr->addLayout(form);auto props=new QHBoxLayout;title=new QLineEdit;title->setPlaceholderText("Custom plot title");props->addWidget(title);auto color=new QPushButton("Color");props->addWidget(color);auto grid=new QCheckBox("Grid");grid->setChecked(true);props->addWidget(grid);rr->addLayout(props);plot=new Plot;rr->addWidget(plot,1);split->addWidget(right);split->setSizes({430,800});
 connect(color,&QPushButton::clicked,this,[&]{auto c=QColorDialog::getColor(plot->ink,this);if(c.isValid()){plot->ink=c;plot->update();}});connect(grid,&QCheckBox::toggled,this,[&](bool b){plot->grid=b;plot->update();});for(auto c:{type,xc,yc})connect(c,&QComboBox::currentIndexChanged,this,[&]{refresh();});connect(bins,&QSpinBox::valueChanged,this,[&]{refresh();});connect(title,&QLineEdit::textChanged,this,[&]{refresh();});connect(table,&QTableWidget::cellChanged,this,[&]{refresh();});statusBar()->showMessage("Open a CSV file or edit the sample dataset");populate({{"Hours","Marks","Group"},{"1","42","A"},{"2","55","B"},{"3","62","A"},{"4","75","B"},{"5","88","A"},{"6","91","B"}});
 }
 void populate(const DataLoader::Table& rows){if(rows.empty())return;loading=true;table->clear();table->setColumnCount(int(rows[0].size()));table->setRowCount(int(rows.size()-1));xc->clear();yc->clear();for(int j=0;j<table->columnCount();++j){auto h=QString::fromStdString(rows[0][j]);table->setHorizontalHeaderItem(j,new QTableWidgetItem(h));xc->addItem(h);yc->addItem(h);}for(int i=1;i<int(rows.size());++i)for(int j=0;j<table->columnCount()&&j<int(rows[i].size());++j)table->setItem(i-1,j,new QTableWidgetItem(QString::fromStdString(rows[i][j])));yc->setCurrentIndex(std::min(1,yc->count()-1));loading=false;refresh();}
 void load(QString f){try{populate(DataLoader::loadCSV(f.toStdString()));}catch(const std::exception&e){QMessageBox::warning(this,"Import",e.what());}}
 QString cell(int i,int j){auto x=table->item(i,j);return x?x->text():QString();}
 void refresh(){if(loading||xc->currentIndex()<0)return;plot->pts.clear();plot->bars.clear();plot->values.clear();plot->svg.clear();plot->kind=type->currentText();plot->title=title->text().isEmpty()?plot->kind:title->text();plot->xl=xc->currentText();plot->yl=yc->currentText();std::vector<double>x,y;std::vector<std::string> cats;std::map<QString,double> agg;int missing=0;for(int i=0;i<table->rowCount();++i){auto s=cell(i,xc->currentIndex()).trimmed();bool ok=false,ok2=false;double a=s.toDouble(&ok),b=cell(i,yc->currentIndex()).toDouble(&ok2);if(!s.isEmpty())cats.push_back(s.toStdString());if(ok&&std::isfinite(a))x.push_back(a);else ++missing;if(ok&&ok2&&std::isfinite(a)&&std::isfinite(b)){plot->pts.push_back({a,b});y.push_back(b);}if(!s.isEmpty()&&ok2&&std::isfinite(b))agg[s]+=b;}
 try{auto k=plot->kind;if(k=="Histogram")plot->svg=QByteArray::fromStdString(Renderer::renderHistogram(Histogram::build(x,bins->value()),800,500,plot->title.toStdString(),{},plot->xl.toStdString(),"Frequency"));else if(k=="KDE")plot->svg=QByteArray::fromStdString(Renderer::renderKDE(KDEPlot::estimate(x),800,500,plot->title.toStdString(),{},plot->xl.toStdString(),"Density"));else if(k=="Count")plot->svg=QByteArray::fromStdString(Renderer::renderCountPlot(CountPlot::calculate(cats),800,500,plot->title.toStdString(),{},plot->xl.toStdString(),"Count"));else if(k=="Pie"||k=="Donut"||k=="Bar"){plot->pts.clear();for(auto a:agg){if(a.second<0)throw std::invalid_argument("Nonnegative category totals required");plot->bars.push_back({a.first,a.second});}}else if(k=="Box"){plot->pts.clear();dv::validate(x);for(double a:x)plot->values.push_back(a);plot->yl=plot->xl;plot->xl="";}else if(k=="ECDF"){dv::validate(x);std::sort(x.begin(),x.end());plot->pts.clear();for(size_t i=0;i<x.size();++i)plot->pts.push_back({x[i],double(i+1)/x.size()});plot->yl="Cumulative probability";}else if(k=="Regression"){std::vector<double>a,b;for(auto q:plot->pts){a.push_back(q.x());b.push_back(q.y());}auto f=dv::regression(a,b);statusBar()->showMessage(QString("Slope %1 | R² %2 | Pearson r %3").arg(f.slope).arg(f.r2).arg(f.r));}
 if(!x.empty())summary->setText(QString("Numeric observations: %1 | Missing/non-numeric: %2\nMean: %3 | Median: %4\nSD: %5 | Q1: %6 | Q3: %7").arg(qulonglong(x.size())).arg(missing).arg(Statistics::mean(x)).arg(Statistics::median(x)).arg(Statistics::standardDeviation(x)).arg(dv::quantile(x,.25)).arg(dv::quantile(x,.75)));else summary->setText(QString("Rows: %1 | Categorical column").arg(table->rowCount()));}
 catch(const std::exception&e){plot->pts.clear();plot->bars.clear();plot->values.clear();plot->svg.clear();statusBar()->showMessage(e.what());}plot->update();}
 void save(){auto f=QFileDialog::getSaveFileName(this,"Save CSV",{},"CSV (*.csv)");if(f.isEmpty())return;QFile file(f);if(!file.open(QIODevice::WriteOnly))return;auto quote=[](QString s){s.replace("\"","\"\"");return "\""+s+"\"";};for(int i=-1;i<table->rowCount();++i){QStringList row;for(int j=0;j<table->columnCount();++j)row<<quote(i<0?table->horizontalHeaderItem(j)->text():cell(i,j));file.write((row.join(",")+"\n").toUtf8());}}
 void exportPlot(){auto f=QFileDialog::getSaveFileName(this,"Export plot",{},"PNG (*.png);;PDF (*.pdf);;SVG (*.svg)");if(f.isEmpty())return;if(f.endsWith(".pdf",Qt::CaseInsensitive)){QPdfWriter w(f);w.setResolution(144);QPainter p(&w);plot->draw(p,QRectF(0,0,w.width(),w.height()));}else if(f.endsWith(".svg",Qt::CaseInsensitive)){if(plot->svg.isEmpty()){QMessageBox::information(this,"SVG","SVG currently supported for original three plots; use PNG or PDF.");return;}QFile out(f);if(out.open(QIODevice::WriteOnly))out.write(plot->svg);}else{QImage img(1600,1000,QImage::Format_ARGB32);QPainter p(&img);plot->draw(p,img.rect());p.end();img.save(f);}}
};
int main(int argc,char**argv){QApplication app(argc,argv);app.setStyle("Fusion");app.setFont(QFont("Arial",10));Studio w;w.show();return app.exec();}
