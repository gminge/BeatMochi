#include <QtWidgets>
#include "audio.h"
#include "frost.h"

class Pet : public QWidget {
    QSettings prefs{"BeatPet","BeatPet"};
    QProcess capture, players;
    QTimer frames, poll;
    QElapsedTimer last;
    Spectrum audio;
    QByteArray pcm;
    QImage avatar;
    QString track, source;
    QStringList names={"正在播放","频谱","波形","音量","主频音名"};
    QList<int> active;
    QList<int> order={0,1,2,3,4};
    struct Preset {QString path,name; QColor accent,ink;};
    QList<Preset> presets;
    QColor accent;
    void choose(const Preset &item){
        loadImage(item.path);
        accent=item.accent;
        Frost::tone=item.ink;
        if(!testing)prefs.setValue("color",accent);
        update();
    }
    int sizePx, strength, side, heightPx;
    double bounce=0, velocity=0, averageDb=-55;
    QPoint offset;
    bool dragging=false, testing, dragEnabled=true;
    void updateHint(){
        setToolTip(dragEnabled ? "右键设置 · 左键拖动 · 拖入图片更换外观"
                               : "位置已锁定 · 右键开启左键拖动 · 拖入图片更换外观");
    }
    void setPetSize(int px){
        sizePx=px;
        prefs.setValue("size",px);
        layoutPet();
    }

    bool hyprland=false;
    QProcess clientQuery;
    QString petAddress;
    QProcess windowUpdate;

    void queryPosition(){
        if(clientQuery.state()==QProcess::NotRunning && windowUpdate.state()==QProcess::NotRunning)
            clientQuery.start("hyprctl",{"clients","-j"});
    }
    void syncWindow(){
        auto clients=QJsonDocument::fromJson(clientQuery.readAllStandardOutput()).array();
        for(auto entry:clients){
            auto w=entry.toObject();
            if(w["pid"].toInteger()!=QCoreApplication::applicationPid() ||
               w["initialTitle"].toString()!=windowTitle() || !w["mapped"].toBool())continue;
            auto at=w["at"].toArray();
            if(at.size()!=2)continue;
            QPoint current(at[0].toInt(),at[1].toInt());
            QString address="address:"+w["address"].toString();
            bool first=petAddress.isEmpty();
            if(!first && address==petAddress && w["pinned"].toBool() && w["floating"].toBool()){
                if(prefs.value("hyprPos").toPoint()!=current) prefs.setValue("hyprPos",current);
                return;
            }
            petAddress=address;
            QStringList commands;
            if(!w["floating"].toBool())commands<<"dispatch setfloating "+petAddress;
            for(QString prop:{"noborder true","bordersize 0","noshadow true","noblur true"})
                commands<<"dispatch setprop "+petAddress+" "+prop;
            if(!w["pinned"].toBool())commands<<"dispatch pin "+petAddress;
            auto pos=prefs.value("hyprPos",current).toPoint();
            if(first && pos!=current && QGuiApplication::screenAt(pos+rect().center()))
                commands<<QString("dispatch movewindowpixel exact %1 %2,%3").arg(pos.x()).arg(pos.y()).arg(petAddress);
            windowUpdate.start("hyprctl",{"--batch",commands.join(" ; ")});
            return;
        }

    }
    void loadImage(QString path){
        if(path.isEmpty()) {avatar={};return;}
        QImageReader reader(path);
        reader.setAutoTransform(true);
        if(reader.size().isValid() && qMax(reader.size().width(),reader.size().height())>1200)
            reader.setScaledSize(reader.size().scaled(1200,1200,Qt::KeepAspectRatio));
        QImage img=reader.read();
        if(img.isNull()){
            QMessageBox::warning(this,"无法读取图片",reader.errorString());return;
        }
        avatar=img;
        if(!testing)prefs.setValue("image",path);
        update();
    }
    static constexpr double minBounce=-.38;
    int petWidth;
    double vertical(double b) const { return 1+strength*.01*b; }
    double horizontal(double b) const {
        return std::min(1.5,std::pow(vertical(b),-.55));
    }
    void layoutPet(){
        petWidth=qCeil(sizePx*horizontal(minBounce));
        heightPx=qMax(qCeil(sizePx*(1+strength*.01)),int(active.size()*65-7));
        setFixedSize(petWidth+(active.empty()?0:206)+12,heightPx+12);
        update();
    }
    void startAudio(){
        if(capture.state()!=QProcess::NotRunning)return;
        pcm.clear();
        capture.start("parec",{"-d","@DEFAULT_MONITOR@","--raw","--format=s16le","--rate=24000","--channels=1","--latency-msec=40"});
    }
    void refresh(){
        startAudio();
        if(players.state()==QProcess::NotRunning)
            players.start("playerctl",{"-a","metadata","-f","{{status}}\t{{playerName}}\t{{artist}}\t{{title}}"});
    }
    void readPlayers(){
        source.clear();track.clear();
        for(auto line:QString::fromUtf8(players.readAllStandardOutput()).split('\n')){
            auto f=line.split('\t');
            if(f.size()<4)continue;
            bool playing=f[0]=="Playing";
            if(!source.isEmpty()&&!playing)continue;
            source=(playing?"▶  ":f[0]=="Paused"?"Ⅱ  ":"■  ")+f[1];
            track=f[3]+(f[2].isEmpty()?QString():" · "+f[2]);
            if(playing)break;
        }
    }
    void tick(){
        if(last.isValid() && last.elapsed()>350){
            last.invalidate();
            pcm.clear();
            audio.analyze(QByteArray(2*Spectrum::N,0));
        }
        // Compare the last 25 ms with the recent loudness of this track.
        double power=0;
        for(int i=Spectrum::N-600;i<Spectrum::N;i++)
            power+=audio.signal[i]*audio.signal[i];
        double db=10*log10(power/600+1e-9);
        double gate=std::clamp((db+58)/22,0.,1.);
        double contrast=std::tanh((db-averageDb)/4.5);
        averageDb+=.075*(qMax(-55.,db)-averageDb);
        double target=gate*(.12+.13*audio.level+(contrast>0?.78:.56)*contrast);
        velocity=.45*velocity+.62*(target-bounce);
        bounce=std::clamp(bounce+velocity,minBounce,1.);
        if(bounce==1 || bounce==minBounce)velocity=0;
        update();
    }
    void card(QPainter &p,int id){
        p.setPen(Qt::NoPen);
        const QColor edge(19,17,38,185);
        auto label=[&](QString s,int x,int y,int w,int px,QColor c){
            QFont f=font();f.setPixelSize(px);f.setWeight(QFont::DemiBold);p.setFont(f);
            QRect bounds(x,y,w,px+9);
            auto flags=Qt::AlignVCenter|Qt::AlignLeft;
            s=p.fontMetrics().elidedText(s,Qt::ElideRight,w);
            p.setPen(QColor(12,10,26,135));
            for(auto d:{QPoint(-1,0),QPoint(1,0),QPoint(0,-1),QPoint(0,1),QPoint(0,2)})
                p.drawText(bounds.translated(d),flags,s);
            p.setPen(c);
            p.drawText(bounds,flags,s);
        };
        QColor dim("#f1efff");
        if(id==0){
            bool online=testing||last.isValid();
            label(source.isEmpty()?"系统音频":source,14,5,169,12,accent);
            label(!online?"等待音频连接":track.isEmpty()?(audio.level>0?"正在播放":"等待播放"):track,14,25,169,14,Qt::white);
        }else if(id==1){
            p.setPen(QPen(edge,1.2));
            for(int i=0;i<24;i++){
                double h=4+40*audio.bars[i];
                p.setBrush(accent.lighter(100+i));p.drawRoundedRect(QRectF(15+i*7,29-h/2,5,h),2.5,2.5);
            }
        }else if(id==2){
            QPainterPath path;path.moveTo(12,29);
            for(int i=0;i<=172;i++)
                path.lineTo(12+i,29-21*std::tanh(4*audio.signal[i*4]));
            p.setBrush(Qt::NoBrush);p.setPen(QPen(edge,4,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPath(path);
            p.setPen(QPen(accent,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPath(path);
        }else if(id==3){
            label("音量",14,6,68,12,dim);
            label(QString::number(audio.db,'f',1)+" dBFS",94,6,96,12,accent);
            p.setPen(QPen(edge,1));
            for(int i=0;i<28;i++){
                p.setBrush(i<qRound(audio.level*28)?(i>24?QColor("#ff967e"):accent):QColor(255,255,255,96));
                p.drawRoundedRect(15+i*6,33,4,12,2,2);
            }
        }else{
            label(audio.note(),14,10,85,26,accent);
            label("主频",104,5,75,11,dim);
            label(audio.hz?QString::number(qRound(audio.hz))+" Hz":"— Hz",104,23,85,14,Qt::white);
        }
    }
public:
    explicit Pet(bool test):QWidget(nullptr,Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint),testing(test){
        setAttribute(Qt::WA_TranslucentBackground);
        setAcceptDrops(true);
        setWindowTitle("BeatMochi 音乐桌宠");
        dragEnabled=prefs.value("dragEnabled",true).toBool();
        updateHint();
        sizePx=prefs.value("size",180).toInt();
        strength=test?100:prefs.value("stretchPercent",100).toInt();
        side=prefs.value("side",0).toInt();
        QFile catalog(":/presets.txt");
        if(!catalog.open(QIODevice::ReadOnly))qFatal("Missing presets");
        while(!catalog.atEnd()){
            auto row=QString::fromUtf8(catalog.readLine()).trimmed().split(' ');
            if(row.size()!=4)qFatal("Invalid preset");
            presets.append(Preset{":/imggg/"+row[0]+"_Mascot_Preview.png",row[1],QColor(row[2]),QColor(row[3])});
        }
        auto savedImage=test?QString():prefs.value("image").toString();
        auto item=std::find_if(presets.begin(),presets.end(),[&](auto &v){return v.path==savedImage;});
        bool fallback=savedImage.isEmpty() || !QFile::exists(savedImage);
        auto &palette=item==presets.end()?presets.first():*item;
        Frost::meadow=test||prefs.value("meadow",true).toBool();
        Frost::tone=palette.ink;
        accent=fallback?palette.accent:prefs.value("color",palette.accent).value<QColor>();
        if(fallback)choose(presets.first());
        else loadImage(savedImage);
        if(avatar.isNull())choose(presets.first());
        if(!test){
            auto saved=prefs.value("order").toList();
            QList<int> ids;
            for(auto v:saved)ids.append(v.toInt());
            auto sorted=ids;
            std::sort(sorted.begin(),sorted.end());
            if(sorted==order)order=ids;
        }
        for(int i:order)
            if(test||prefs.value(QString::number(i),i==0||i==1||i==4).toBool())active<<i;
        layoutPet();
        if(test)return;
        hyprland=qEnvironmentVariableIsSet("HYPRLAND_INSTANCE_SIGNATURE") &&
                  !QStandardPaths::findExecutable("hyprctl").isEmpty();
        if(hyprland){
            connect(&clientQuery,&QProcess::finished,this,&Pet::syncWindow);
            QTimer::singleShot(80,this,&Pet::queryPosition);
            connect(&poll,&QTimer::timeout,this,&Pet::queryPosition);
        }
        auto area=screen()->availableGeometry();
        move(prefs.value("pos",area.bottomRight()-QPoint(width()+32,height()+50)).toPoint());
        if(!QGuiApplication::screenAt(geometry().center()))move(area.center()-rect().center());
        connect(&capture,&QProcess::readyReadStandardOutput,this,[this]{
            pcm+=capture.readAllStandardOutput();
            if(pcm.size()>=2*Spectrum::N){
                pcm.remove(0,(pcm.size()-2*Spectrum::N)/2*2);
                audio.analyze(pcm);
                last.restart();
            }
        });
        connect(&players,&QProcess::finished,this,[this]{readPlayers();});
        connect(&poll,&QTimer::timeout,this,&Pet::refresh);
        connect(&frames,&QTimer::timeout,this,&Pet::tick);
        refresh();poll.start(1500);frames.start(33);
    }
    ~Pet(){
        for(auto proc:{&players,&capture,&clientQuery,&windowUpdate})if(proc->state()!=QProcess::NotRunning){
            proc->kill();proc->waitForFinished();
        }
    }
    bool check(){
        if(presets.size()!=14)return false;
        for(auto &v:presets){
            if(!v.accent.isValid() || !v.ink.isValid() || QImage(v.path).isNull())return false;
        }
        choose(presets[1]);
        if(accent!=presets[1].accent||Frost::tone!=presets[1].ink)return false;
        choose(presets.first());
        QContextMenuEvent request(QContextMenuEvent::Mouse,{0,0},{0,0});
        contextMenuEvent(&request);
        Frost::meadow=false;
        contextMenuEvent(&request);
        Frost::meadow=true;
        QByteArray data(Spectrum::N*2,0);
        audio.analyze(data);
        if(audio.hz||audio.level)return false;
        for(int i=0;i<Spectrum::N;i++)
            qToLittleEndian<qint16>(16000*sin(2*M_PI*440*i/Spectrum::rate),data.data()+2*i);
        audio.analyze(data);tick();
        track="BeatMochi";source="▶  Music";
        tick();
        auto preview=grab().toImage();
        if(audio.note()!="A4" || abs(audio.hz-440)>=1 || bounce<.9 ||
           preview.pixelColor(side?12:petWidth+24,(heightPx-active.size()*65+7)/2+10).alpha()!=0 ||
           !preview.save("preview.png"))return false;
        audio.analyze(QByteArray(Spectrum::N*2,0));
        for(int i=0;i<3;i++)tick();
        if(bounce>-.15)return false;
        for(int i=0;i<30;i++)tick();
        if(abs(bounce)>=.001)return false;
        // Test the painted bounds of a full-size square at both extremes.
        avatar=QImage(200,200,QImage::Format_ARGB32);
        avatar.fill(Qt::white);
        strength=160;
        active.clear();
        layoutPet();
        for(double b:{minBounce,0.,1.}){
            bounce=b;
            auto img=grab().toImage();
            double d=img.devicePixelRatio();
            QRect bounds;
            for(int y=0;y<img.height();++y)
                for(int x=0;x<img.width();++x)
                    if(qAlpha(img.pixel(x,y))>127)bounds|=QRect(x,y,1,1);
            if(abs(bounds.center().x()-img.width()*.5)>2 ||
               abs(bounds.bottom()+1-(heightPx+6)*d)>2 ||
               abs(bounds.width()-sizePx*horizontal(b)*d)>2 ||
               abs(bounds.height()-sizePx*vertical(b)*d)>2)return false;
        }
        return horizontal(minBounce)>1 && horizontal(1)<1;
    }
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.save();
        p.translate(6+petWidth*.5+(side&&!active.empty()?206:0),heightPx+6);
        double scale=sizePx/200.;
        p.scale(scale*horizontal(bounce),scale*vertical(bounce));
        p.translate(-100,-200);
        if(!avatar.isNull()){
            QSize s=avatar.size().scaled(200,200,Qt::KeepAspectRatio);
            p.drawImage(QRect(QPoint((200-s.width())/2,200-s.height()),s),avatar);
        }
        p.restore();
        p.translate(side?6:petWidth+16,6+(heightPx-active.size()*65+7)/2);
        for(int id:active){p.save();card(p,id);p.restore();p.translate(0,65);}
    }
    void dragEnterEvent(QDragEnterEvent *e) override{
        if(e->mimeData()->hasUrls())e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e) override{
        if(!e->mimeData()->urls().empty())loadImage(e->mimeData()->urls().first().toLocalFile());
    }
    void mousePressEvent(QMouseEvent *e) override{
        if(dragEnabled && e->button()==Qt::LeftButton){
            offset=e->globalPosition().toPoint()-pos();
            dragging=!windowHandle()->startSystemMove();
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override{
        if(dragEnabled && dragging && e->buttons()&Qt::LeftButton)move(e->globalPosition().toPoint()-offset);
    }
    void moveEvent(QMoveEvent*) override{if(!testing&&!hyprland&&isVisible())prefs.setValue("pos",pos());}
    void contextMenuEvent(QContextMenuEvent *e) override{
        Frost::Menu menu("桌宠设置","BEATMOCHI  /  SETTINGS");
        Frost::portrait=avatar.scaled(128,128,Qt::KeepAspectRatio,Qt::SmoothTransformation);
        auto gallery=menu.branch("预设形象","AVATAR  /  COLLECTION");
        for(const auto &item:presets){
            auto action=gallery->addAction(QIcon(item.path),item.name,this,[this,item]{choose(item);});
            action->setData(QVariantList{item.accent,item.ink});
            action->setCheckable(true);
            action->setChecked(testing?item.path==presets.first().path:prefs.value("image").toString()==item.path);
        }
        auto themes=menu.branch("界面主题","DISPLAY  /  THEME");
        for(bool field:{true,false}){
            auto action=themes->addAction(field?"Luma":"Echo",this,[this,field]{
                Frost::meadow=field;prefs.setValue("meadow",field);
            });
            action->setCheckable(true);action->setChecked(Frost::meadow==field);
        }
        auto sizes=menu.branch("桌宠大小","AVATAR  /  SIZE");
        sizes->menuAction()->setText(QString("桌宠大小（%1 px）").arg(sizePx));
        for(int px:{80,120,180,240,320,400,500}){
            auto preset=sizes->addAction(QString("%1 px").arg(px),this,[this,px]{setPetSize(px);});
            preset->setCheckable(true);
            preset->setChecked(sizePx==px);
        }
        sizes->addSeparator();
        sizes->addAction("自定义大小…",this,[this]{
            setPetSize(Frost::number(this,sizePx,true));
        });
        auto drag=menu.addAction("允许左键拖动");
        drag->setCheckable(true);
        drag->setChecked(dragEnabled);
        connect(drag,&QAction::toggled,this,[this](bool on){
            dragEnabled=on;
            dragging=false;
            prefs.setValue("dragEnabled",on);
            updateHint();
        });
        menu.addSeparator();
        menu.addAction("选择本地图片…",this,[this]{ 
            QFileDialog picker(this,"选择桌宠图片");
            picker.setOption(QFileDialog::DontUseNativeDialog);
            picker.setFileMode(QFileDialog::ExistingFile);
            picker.setStyleSheet(Frost::controls());
            picker.setLabelText(QFileDialog::Accept,"选择");
            picker.setLabelText(QFileDialog::Reject,"取消");
            if(picker.exec()&&!picker.selectedFiles().isEmpty())loadImage(picker.selectedFiles().first());
        });
        menu.addSeparator();
        for(int i:order){
            auto a=menu.addAction(names[i]);a->setCheckable(true);a->setChecked(active.contains(i));
            connect(a,&QAction::triggered,this,[this,i](bool on){
                if(on){active<<i;std::sort(active.begin(),active.end(),[this](int a,int b){return order.indexOf(a)<order.indexOf(b);});}else active.removeAll(i);
                prefs.setValue(QString::number(i),on);layoutPet();
            });
        }
        menu.addSeparator();
        auto top=menu.branch("将组件移到顶部","DISPLAY  /  ORDER");
        top->setEnabled(!active.isEmpty());
        for(int i:active)top->addAction(names[i],this,[this,i]{
            order.move(order.indexOf(i),0);
            active.move(active.indexOf(i),0);
            QVariantList saved;
            for(int id:order)saved<<id;
            prefs.setValue("order",saved);
            update();
        });
        menu.addAction(side?"组件移到右侧":"组件移到左侧",this,[this]{side=!side;prefs.setValue("side",side);update();});
        menu.addAction("组件配色…",this,[this]{
            auto c=Frost::color(this,accent);
            if(c.isValid()){accent=c;prefs.setValue("color",accent);}
        })->setData(accent);
        menu.addAction(QString("伸缩幅度（%1%）").arg(strength),this,[this]{
            strength=Frost::number(this,strength,false);
            prefs.setValue("stretchPercent",strength);layoutPet();
        });
        menu.addAction("重新连接默认音频输出",this,[this]{capture.kill();capture.waitForFinished();startAudio();});
        menu.addSeparator();
        menu.addAction("退出",qApp,&QApplication::quit)->setData("quit");
        if(testing){
            menu.resize(menu.sizeHint());gallery->resize(gallery->sizeHint());
            menu.setActiveAction(themes->menuAction());
            menu.grab().save(Frost::meadow?"meadow.png":"frost.png");
            if(Frost::meadow)gallery->grab().save("gallery.png");
            return;
        }
        menu.exec(e->globalPos());
    }
};

int main(int argc,char **argv){
    if(qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("DISPLAY"))
        qputenv("QT_QPA_PLATFORM","xcb");
    QApplication app(argc,argv);
    app.setOrganizationName("BeatMochi");app.setApplicationName("BeatMochi");
    bool test=app.arguments().contains("--test");
    Pet pet(test);
    if(test)return pet.check()?0:1;
    pet.show();return app.exec();
}
