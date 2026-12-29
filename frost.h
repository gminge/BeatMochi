#pragma once
#include <QtWidgets>

namespace Frost {
inline bool meadow=true;
inline QColor tone("#734E84");
inline QImage portrait;
inline const QColor navy("#162550"), red("#bc2446"), ice("#ecf3ff");
inline void diamond(QPainter &p,int x,int y,int r,QColor color){
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(QPolygon{{x,y-r},{x+r,y},{x,y+r},{x-r,y}});
}
inline void pasture(QPainter &p,int w,int h,const QString &title,const QString &caption){
    p.fillRect(0,0,w,h,QColor("#fff9e9"));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(167,128,70,32));
    for(int x=6;x<w;x+=13)for(int y=68;y<h;y+=13)p.drawEllipse(QPoint(x,y),1,1);
    p.fillRect(0,0,w,63,QColor("#cfebe8"));
    auto oval=[&](int x,int y,int width,int height,const QColor &color){
        p.setBrush(color);p.drawEllipse(x,y,width,height);
    };
    oval(w-51,7,33,33,QColor("#ffcc59"));
    for(int x:{w-97,w-30}){
        oval(x-7,23,29,8,Qt::white);oval(x,18,14,12,Qt::white);
    }
    p.save();p.setClipRect(0,0,w,63);
    oval(w/3,40,w,65,QColor("#aecf82"));
    oval(-60,50,w+26,64,QColor("#7da969"));
    for(int x=15;x<w;x+=19){
        int y=58-(x%7);
        for(int d:{-1,1}){
            oval(x-1,y+d*2-1,2,2,Qt::white);oval(x+d*2-1,y-1,2,2,Qt::white);
        }
        oval(x-1,y-1,2,2,QColor("#ffd256"));
    }
    p.restore();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    auto size=portrait.size().scaled(68,62,Qt::KeepAspectRatio);
    p.drawImage(QRect(QPoint((72-size.width())/2,62-size.height()),size),portrait);
    QFont f("Noto Sans CJK SC");f.setWeight(QFont::Bold);f.setPixelSize(17);
    p.setPen(QColor("#3c372b"));p.setFont(f);p.drawText(70,25,title);
    f.setPixelSize(10);f.setLetterSpacing(QFont::AbsoluteSpacing,1);
    p.setFont(f);p.setPen(tone);p.drawText(71,41,caption);
    p.setPen(QPen(QColor("#b3996c"),1,Qt::DashLine));
    p.drawLine(10,h-11,w-10,h-11);
    p.setPen(QColor("#b7aa88"));p.setBrush(Qt::NoBrush);p.drawRect(0,0,w-1,h-1);
}
inline void panel(QWidget *widget,const QString &title,const QString &subtitle){
    QPainter p(widget);
    const int w=widget->width(),h=widget->height();
    p.setRenderHint(QPainter::Antialiasing);
    if(meadow){pasture(p,w,h,title,subtitle);return;}
    QLinearGradient paper(0,0,w,h);
    paper.setColorAt(0,QColor("#b9cee9"));paper.setColorAt(.46,QColor("#fafaff"));
    paper.setColorAt(1,QColor("#c8d9f3"));
    p.fillRect(widget->rect(),paper);
    for(int i=-h;i<w;i+=26){
        p.setPen(QColor(255,255,255,75));p.drawLine(i,0,i+h,h);
        p.setPen(QColor(68,99,176,14));p.drawLine(i,h,i+h,0);
    }
    QLinearGradient sky(0,0,w,45);
    sky.setColorAt(0,QColor("#0e193b"));sky.setColorAt(.7,QColor("#304486"));sky.setColorAt(1,navy);
    p.fillRect(0,0,w,61,sky);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(142,189,250,48));
    p.drawPolygon(QPolygon{{w-152,61},{w-91,26},{w-79,35},{w-55,9},{w-26,41},{w,22},{w,61}});
    p.setBrush(QColor(218,233,255,58));
    p.drawPolygon(QPolygon{{w-94,61},{w-45,33},{w-36,39},{w-9,15},{w,26},{w,61}});
    p.fillRect(0,60,w,2,red);
    p.save();p.translate(34,30);
    for(int sign:{-1,1}){
        p.save();p.scale(sign,1);
        p.setPen(QPen(red.lighter(120),3));p.drawPolyline(QPolygon{{0,-17},{20,3},{23,0}});
        p.setPen(QPen(ice,3));p.drawPolyline(QPolygon{{0,-10},{0,8},{10,18}});
        p.drawLine(0,5,9,-4);
        p.restore();
    }
    diamond(p,0,-18,4,QColor("#48ebe9"));
    diamond(p,0,19,4,red.lighter(130));p.restore();
    p.setPen(Qt::white);
    QFont f("Noto Serif CJK SC");f.setWeight(QFont::Bold);f.setPixelSize(19);
    p.setFont(f);p.drawText(70,29,title);
    f.setFamily("DejaVu Sans");f.setPixelSize(9);f.setLetterSpacing(QFont::AbsoluteSpacing,1.6);
    p.setFont(f);p.setPen(QColor("#c0e7ff"));p.drawText(71,47,subtitle);
    p.setPen(QPen(navy,1));p.drawRect(0,0,w-1,h-1);
    p.fillRect(1,h-5,w-2,4,navy);
    for(int i=-1;i<=1;i++)diamond(p,w/2+i*10,h-6,i?3:5,i?navy:red);
}

class Menu : public QMenu {
    QString heading,caption;
public:
    Menu(QString title,QString sub,QWidget *parent=nullptr):QMenu(title,parent),heading(title),caption(sub){
        setStyleSheet("QMenu{padding:36px 9px;min-width:250px;font:14px 'Noto Sans CJK SC';}"
                      "QMenu::item{padding:6px 34px;}QMenu::separator{height:9px;}");
        // Reserve the title area independently of the symmetric menu margins.
        auto header=addAction(" ");
        header->setEnabled(false);
        header->setData("header");
        setSeparatorsCollapsible(false);
    }
    Menu *branch(QString name,QString code){
        auto m=new Menu(name,code,this);
        addMenu(m);
        return m;
    }
protected:
    void paintEvent(QPaintEvent*) override{
        panel(this,heading,caption);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont f("Noto Sans CJK SC");f.setPixelSize(14);f.setWeight(QFont::Medium);p.setFont(f);
        for(auto a:actions()){
            QRect r=actionGeometry(a);
            if(r.isEmpty() || a->data()=="header")continue;
            int y=r.center().y(),x=width()-25;
            if(a->isSeparator()){
                if(meadow){
                    p.setPen(QPen(QColor("#cab894"),1,Qt::DashLine));p.drawLine(19,y,width()-19,y);
                    continue;
                }
                p.fillRect(19,y,width()-38,1,QColor("#9bafd0"));
                diamond(p,width()/2,y,3,red);
                continue;
            }
            bool hover=a==activeAction() && a->isEnabled();
            QColor ink=hover?Qt::white:!a->isEnabled()?QColor("#8592aa"):a->data()=="quit"?red:navy;
            if(meadow){
                if(a->isEnabled() && !hover && a->data()!="quit")ink=QColor("#473a31");
                if(hover){
                    p.setPen(Qt::NoPen);p.setBrush(tone);
                    p.drawRoundedRect(r.adjusted(1,1,-1,-1),15,15);
                }
            }else if(hover){
                QLinearGradient band(8,0,width()-8,0);
                band.setColorAt(0,navy);band.setColorAt(.68,QColor("#374e96"));band.setColorAt(1,navy);
                p.fillRect(r,band);p.fillRect(r.left(),r.top(),4,r.height(),red);
            }
            if(!a->icon().isNull()){
                a->icon().paint(&p,QRect(12,y-15,30,30));
                auto colors=a->data().toList();
                if(colors.size()==2){
                    p.setPen(QPen(Qt::white,1));
                    for(int i=0;i<2;i++){
                        p.setBrush(colors[i].value<QColor>());
                        p.drawEllipse(QPoint(x-26+i*11,y),7,7);
                    }
                }
                if(a->isChecked())diamond(p,x,y,6,hover?ice:meadow?tone:red);
            }else if(meadow && a->isCheckable()){
                p.setPen(Qt::NoPen);p.setBrush(a->isChecked()?(hover?ice:tone):QColor("#d7cbb7"));
                p.drawRoundedRect(15,y-6,22,13,6,6);
                p.setBrush(hover&&a->isChecked()?tone:Qt::white);
                p.drawEllipse(QPoint(a->isChecked()?30:22,y),5,5);
            }else if(a->isCheckable()){
                diamond(p,26,y,8,hover?ice:navy);
                diamond(p,26,y,6,hover?navy:ice);
                if(a->isChecked())diamond(p,26,y,5,hover?QColor("#4af6ec"):red);
            }else if(a->data().canConvert<QColor>() && a->data().value<QColor>().isValid()){
                diamond(p,26,y,8,ink);diamond(p,26,y,6,a->data().value<QColor>());
            }else{
                if(meadow){
                    p.setPen(Qt::NoPen);p.setBrush(hover?ice:tone);
                    p.drawEllipse(QPoint(26,y),3,3);
                }else diamond(p,26,y,4,hover?ice:red);
            }
            p.setPen(ink);p.drawText(r.adjusted(35,0,-24,0),Qt::AlignVCenter|Qt::AlignLeft,a->text());
            if(a->menu()){
                p.setPen(QPen(ink,1.8));p.drawPolyline(QPolygon{{x-3,y-5},{x+2,y},{x-3,y+5}});
            }
        }
    }
};

inline QString controls(){
    if(meadow)return QString(R"(
    QWidget {color:#473a31;font:14px "Noto Sans CJK SC";}
    QFileDialog,QColorDialog {background:#fff9e9;}
    QLineEdit,QSpinBox,QComboBox,QAbstractItemView{background:white;border:1px solid #d8c9af;border-radius:8px;padding:5px;selection-background-color:%1;selection-color:white;}
    QPushButton{background:#f7edd8;border:1px solid #cfbfa5;border-radius:14px;padding:6px 15px;}
    QPushButton:default,QPushButton:hover{background:%1;color:white;border:1px solid %1;}
    QSlider::groove:horizontal{height:5px;background:#dacdb6;border-radius:2px;}
    QSlider::sub-page:horizontal{background:%1;}
    QSlider::handle:horizontal{background:%1;border:2px solid white;border-radius:8px;width:13px;margin:-6px 0;}
    )").arg(tone.name());
    return R"(
    QFileDialog,QColorDialog {background:#e1eaf9;}
    QWidget {color:#162550;font:14px 'Noto Sans CJK SC';}
    QLineEdit,QSpinBox,QComboBox,QAbstractItemView{background:#fafcff;border:1px solid #91a8ca;padding:5px;selection-background-color:#304486;selection-color:white;}
    QPushButton{background:#e6eeff;border:1px solid #8399bd;padding:6px 13px;}
    QPushButton:default{background:#192959;color:white;border:1px solid #192959;}
    QPushButton:hover{background:#354b90;color:white;}
    QPushButton:pressed{background:#ad2441;color:white;}
    QSlider::groove:horizontal{height:4px;background:#a6b7d4;}
    QSlider::sub-page:horizontal{background:#253c7a;}
    QSlider::handle:horizontal{background:#bc2446;border:2px solid white;width:12px;margin:-6px 0;}
    )";
}

class Editor : public QDialog {
    QString heading,caption;
public:
    QVBoxLayout *body;
    Editor(QWidget *owner,QString title,QString sub):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),heading(title),caption(sub){
        setWindowTitle(title);setStyleSheet(controls());setFixedWidth(360);
        body=new QVBoxLayout(this);body->setContentsMargins(22,83,22,24);body->setSpacing(16);
    }
    QPushButton *buttons(){
        auto row=new QHBoxLayout;
        row->addStretch();
        auto cancel=new QPushButton("取消");
        auto ok=new QPushButton("确定");ok->setDefault(true);
        connect(ok,&QPushButton::clicked,this,&QDialog::accept);
        connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
        row->addWidget(cancel);row->addWidget(ok);body->addLayout(row);
        return ok;
    }
    void paintEvent(QPaintEvent*) override{panel(this,heading,caption);}
    void mousePressEvent(QMouseEvent *e) override{
        if(e->button()==Qt::LeftButton && e->position().y()<62)windowHandle()->startSystemMove();
    }
};

inline int number(QWidget *owner,int value,bool size){
    Editor dialog(owner,size?"桌宠大小":"伸缩幅度",size?"AVATAR  /  SIZE":"MOTION  /  STRETCH");
    auto row=new QHBoxLayout;
    row->addWidget(new QLabel(size?"图片边长":"音乐响应幅度"));row->addStretch();
    auto spin=new QSpinBox;
    spin->setRange(size?80:0,size?500:160);spin->setValue(value);spin->setSuffix(size?" px":" %");
    row->addWidget(spin);dialog.body->addLayout(row);
    auto slider=new QSlider(Qt::Horizontal);
    slider->setRange(spin->minimum(),spin->maximum());slider->setValue(value);
    QObject::connect(slider,&QSlider::valueChanged,spin,&QSpinBox::setValue);
    QObject::connect(spin,&QSpinBox::valueChanged,slider,&QSlider::setValue);
    dialog.body->addWidget(slider);dialog.buttons();
    return dialog.exec()==QDialog::Accepted?spin->value():value;
}
inline QColor color(QWidget *owner,QColor value){
    Editor dialog(owner,"组件配色","DISPLAY  /  COLOR");
    auto row=new QHBoxLayout;
    auto preview=new QLabel;preview->setFixedSize(30,30);
    auto edit=new QLineEdit(value.name());edit->setMaxLength(7);
    auto more=new QPushButton("更多颜色…");more->setAutoDefault(false);
    row->addWidget(preview);row->addWidget(edit);row->addWidget(more);
    dialog.body->addLayout(row);
    auto colors=new QHBoxLayout;
    for(QString hex:{"#79efd0","#58cfff","#4765cd","#a78bfa","#ff83ad","#cc2447","#ffb74b","#ffffff"}){
        auto swatch=new QPushButton;swatch->setFixedSize(32,32);swatch->setAutoDefault(false);
        swatch->setAccessibleName(hex);
        swatch->setStyleSheet("QPushButton{padding:0;background:"+hex+";border:1px solid #8295b5;}QPushButton:hover,QPushButton:focus{border:3px solid #192959;}");
        QObject::connect(swatch,&QPushButton::clicked,edit,[=]{edit->setText(hex);});
        colors->addWidget(swatch);
    }
    dialog.body->addLayout(colors);auto ok=dialog.buttons();
    QObject::connect(more,&QPushButton::clicked,&dialog,[&]{
        QColorDialog picker(QColor(edit->text()),&dialog);
        picker.setOption(QColorDialog::DontUseNativeDialog);
        picker.setWindowTitle("选择颜色");
        picker.setStyleSheet(controls());
        if(picker.exec())edit->setText(picker.selectedColor().name());
    });
    auto refresh=[&]{
        QColor c(edit->text());
        preview->setStyleSheet("border:1px solid #8399bd;background:"+QString(c.isValid()?c.name():"#eeeeee")+";");
        ok->setEnabled(c.isValid());
    };
    QObject::connect(edit,&QLineEdit::textChanged,&dialog,refresh);refresh();
    return dialog.exec()==QDialog::Accepted?QColor(edit->text()):QColor();
}
}
