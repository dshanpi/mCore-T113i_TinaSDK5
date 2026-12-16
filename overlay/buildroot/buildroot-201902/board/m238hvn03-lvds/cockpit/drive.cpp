#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QtGui/QFontDatabase>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QMouseEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QScreen>
#include <QtGui/QTouchEvent>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QProcess>
#include <QtCore/QSocketNotifier>
#include <QtCore/QTimer>
#include <QtNetwork/QNetworkInterface>
#include <fcntl.h>
#include <cerrno>
#include <cstdio>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

static volatile sig_atomic_t quitRequested;
static const char fifo[] = "/run/m238-drive/keys";
static const char wirelessInputFifo[] = "/run/t113-wireless/input";
static const QSize logicalSize(1920,1080);
static const QRect logicalRect(QPoint(0,0),logicalSize);
static const QString names[] = {"CarPlay","Android Auto","CarLife","ICCOA Carlink"};
static const char *accent[] = {"#42e59e","#5eafff","#ffd257","#b19afa"};
static QString family, clockFamily;

static QString readValue(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromLatin1(file.readLine().trimmed()) : QString();
}
static bool adapterFound() {
    QDir dir("/sys/bus/usb/devices");
    for (const auto &d : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QString base = dir.filePath(d);
        if (readValue(base+"/idVendor") != "1314") continue;
        QString pid = readValue(base+"/idProduct");
        if (pid == "1520" || pid == "1521") return true;
    }
    return false;
}
static QString address() {
    for (const auto &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsRunning) ||
            (iface.flags() & QNetworkInterface::IsLoopBack)) continue;
        for (const auto &a : iface.addressEntries())
            if (a.ip().protocol()==QAbstractSocket::IPv4Protocol &&
                !a.ip().toString().startsWith("169.254.")) return a.ip().toString();
    }
    return {};
}
static void label(QPainter &p, QRectF r, QString s, int px, QColor c=Qt::white,
                  int align=Qt::AlignLeft, bool bold=false, QString face={}) {
    QFont f(face.isEmpty()?family:face);
    f.setPixelSize(px);
    f.setBold(bold);
    f.setHintingPreference(QFont::PreferNoHinting);
    p.setFont(f);
    p.setPen(c);
    p.drawText(r,align|Qt::AlignVCenter|Qt::TextSingleLine,s);
}
static void box(QPainter &p, QRectF r, int radius, QBrush bg, QColor edge=Qt::transparent, int w=1) {
    p.setBrush(bg);
    p.setPen(QPen(edge,w));
    p.drawRoundedRect(r,radius,radius);
}
static QPen stroke(QColor c, qreal w) {return QPen(c,w,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);}
static void symbol(QPainter &p,int id,int x,int y,int extent) {
    p.save();
    p.translate(x,y);
    p.scale(extent/80.,extent/80.);
    QColor c(accent[id]);
    p.setPen(Qt::NoPen);
    QLinearGradient grad(0,0,65,80);
    grad.setColorAt(0,c.lighter(115));
    grad.setColorAt(1,c.darker(118));
    box(p,{0,0,80,80},22,grad);
    p.setPen(stroke(Qt::white,4.6));
    p.setBrush(Qt::NoBrush);
    if (id==0) {
        p.drawEllipse(QPointF(40,40),25,25);
        p.setPen(Qt::NoPen); p.setBrush(Qt::white);
        p.drawPolygon(QPolygonF({{34,27},{53,40},{34,53}}));
    } else if (id==1) {
        p.setPen(Qt::NoPen); p.setBrush(Qt::white);
        p.drawPolygon(QPolygonF({{40,11},{68,65},{40,52},{12,65}}));
        p.setBrush(QColor("#1953ac"));
        p.drawPolygon(QPolygonF({{40,36},{55,59},{40,52},{25,59}}));
    } else if (id==2) {
        p.setPen(stroke(QColor("#493816"),4));
        p.drawRoundedRect(QRectF(14,20,52,36),8,8);
        p.drawLine(31,63,49,63);
        p.drawPolyline(QPolygonF({{27,44},{34,33},{42,44},{51,30}}));
    } else {
        p.setPen(stroke(Qt::white,5));
        p.translate(40,40); p.rotate(-39);
        p.drawRoundedRect(QRectF(-29,-12,34,24),12,12);
        p.drawRoundedRect(QRectF(-5,-12,34,24),12,12);
    }
    p.restore();
}
static QRect card(int i) { return {88+442*i,777,418,218}; }
static QRect keyRect(int i) {return {927+(i%3)*144,353+(i/3)*105,127,89};}
static QRect actionRect(int id) {return id==2?QRect(564,657,319,99):QRect(565,612,790,100);}
static const QColor pale("#c1d2e6"), mint("#88f5de");

class Drive : public QWidget {
    QPixmap scene;
    QProcess player, discovery;
    QString pairing;
    QString wireless;
    QString demoState;
    int wirelessInputFd=-1;
    QSocketNotifier *wirelessWriteReady=nullptr;
    bool wirelessPointerDown=false, wirelessReleasePending=false;
    bool qtTouchSequence=false;
    bool wirelessOwnsDisplay=false;
    int primaryTouchId=-1;
    QPoint lastWirelessPoint;

    QRectF uiViewport() const {
        qreal scale=qMin(width()/1920.,height()/1080.);
        QSizeF extent(logicalSize.width()*scale,logicalSize.height()*scale);
        return QRectF(QPointF((width()-extent.width())/2.,(height()-extent.height())/2.),extent);
    }
    QPointF uiPosition(const QPointF &physical) const {
        QRectF area=uiViewport();
        return QPointF((physical.x()-area.left())*1920./area.width(),
                       (physical.y()-area.top())*1080./area.height());
    }
    QPoint wirelessPosition(const QPointF &physical) const {
        // The receiver FIFO is a stable 1920x1080 normalized input protocol.
        // Video fills the physical framebuffer, independently of the UI margins.
        return QPoint(qBound(0,qRound(physical.x()*1919./qMax(1,width()-1)),1919),
                      qBound(0,qRound(physical.y()*1079./qMax(1,height()-1)),1079));
    }
    void closeWirelessInput() {
        if(wirelessWriteReady){
            wirelessWriteReady->setEnabled(false);
            wirelessWriteReady->deleteLater();wirelessWriteReady=nullptr;
        }
        if(wirelessInputFd>=0)::close(wirelessInputFd);
        wirelessInputFd=-1;wirelessPointerDown=false;wirelessReleasePending=false;
    }
    int writeWirelessPoint(bool down) {
        if(wirelessInputFd<0)return -1;
        char packet[64];
        int length=snprintf(packet,sizeof(packet),"%d %d %d\n",
                            lastWirelessPoint.x(),lastWirelessPoint.y(),down?1:0);
        ssize_t count;
        do {count=::write(wirelessInputFd,packet,size_t(length));} while(count<0 && errno==EINTR);
        if(count==length)return 1;
        if(count<0 && (errno==EAGAIN || errno==EWOULDBLOCK))return 0;
        return -1;
    }
    void flushWirelessRelease() {
        if(!wirelessReleasePending)return;
        int result=writeWirelessPoint(false);
        if(result==0){
            // Keep UP pending until the nonblocking FIFO becomes writable.
            if(wirelessWriteReady)wirelessWriteReady->setEnabled(true);
            return;
        }
        if(result<0)fprintf(stderr,"CarPlay input closed before release could be delivered\n");
        closeWirelessInput();
    }
    void releaseWirelessPointer() {
        if(!wirelessPointerDown)return;
        wirelessReleasePending=true;flushWirelessRelease();
    }
    void beginWirelessPointer(const QPointF &point) {
        if(preview || wirelessPointerDown || wirelessReleasePending)return;
        wirelessInputFd=::open(wirelessInputFifo,O_WRONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
        if(wirelessInputFd<0){fprintf(stderr,"CarPlay input is not ready\n");return;}
        struct stat info{};
        if(fstat(wirelessInputFd,&info) || !S_ISFIFO(info.st_mode) || info.st_uid!=geteuid()){
            closeWirelessInput();return;
        }
        lastWirelessPoint=wirelessPosition(point);
        if(writeWirelessPoint(true)!=1){closeWirelessInput();return;}
        wirelessPointerDown=true;
        wirelessWriteReady=new QSocketNotifier(wirelessInputFd,QSocketNotifier::Write,this);
        wirelessWriteReady->setEnabled(false);
        connect(wirelessWriteReady,&QSocketNotifier::activated,this,[this](int){flushWirelessRelease();});
    }
    void moveWirelessPointer(const QPointF &point) {
        if(!wirelessPointerDown || wirelessReleasePending)return;
        QPoint next=wirelessPosition(point);
        if(next==lastWirelessPoint)return;
        lastWirelessPoint=next;
        if(writeWirelessPoint(true)<0)closeWirelessInput();
    }
    void pointerDown(const QPointF &physical) {
        // Read the session at contact start so a newly displayed video owns
        // the touch immediately, without waiting for the 500ms status timer.
        if(syncWirelessDisplay()) {beginWirelessPointer(physical);return;}
        if(wirelessOwnsDisplay)return;
        if(!uiViewport().contains(physical))return;
        localPress(uiPosition(physical).toPoint());
    }
    void pointerUp(const QPointF &physical) {
        if(wirelessPointerDown && !wirelessReleasePending)
            lastWirelessPoint=wirelessPosition(physical);
        releaseWirelessPointer();
    }
    void localPress(const QPoint &pt) {
        if(streaming){if(qEnvironmentVariableIsEmpty("M238_TOUCH"))openPage(-1);return;}
        if(page<0){
            if(QRect(1650,27,219,110).contains(pt)) openPage(4);
            for(int i=0;i<4;i++) if(card(i).contains(pt))openPage(i);
        }else if(!QRect(484,237,952,606).contains(pt)||QRect(1300,250,120,110).contains(pt))openPage(-1);
        else if(page==4 && QRect(925,522,430,66).contains(pt)) command(pt.x()<1140?"1080p":"720p");
        else if(actionRect(page).contains(pt)) activate();
        else if(page==2) for(int i=0;i<12;i++) if(keyRect(i).contains(pt))
            digit(i==9?".":i==10?"0":i==11?"del":QString::number(i+1));
    }
    QString wirelessState() const {
        bool ok=false;
        int pid=readValue("/run/t113-wireless/receiver.pid").toInt(&ok);
        if(!ok || pid<2 || readValue(QString("/proc/%1/comm").arg(pid))!="t113-wireless") return {};
        return readValue("/run/t113-wireless/state");
    }
    bool syncWirelessDisplay() {
        if(preview)return false;
        const QString next=wirelessState();
        if(next!=wireless){
            if(next!="streaming")releaseWirelessPointer();
            wireless=next;
        }
        if(wireless!="streaming")return false;
        if(!wirelessOwnsDisplay){
            wirelessOwnsDisplay=true;
            setUpdatesEnabled(false);
            fprintf(stderr,"CarPlay owns display; Qt drawing suspended, input remains active\n");
        }
        return true;
    }
    void requestUiUpdate() {
        // A queued UI callback must not overwrite a newly arriving video.
        // Only the refresh timer resumes drawing after a disconnected session.
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        QWidget::update();
    }
    QString wirelessLabel() const {
        if(wireless=="streaming")return "无线 CarPlay 画面接收中";
        if(wireless=="wifi")return "认证通过 · 等待 Wi-Fi 接续";
        if(wireless=="authenticated")return "手机认证通过";
        if(wireless=="failed")return "连接未完成 · 正在诊断";
        if(wireless=="unavailable")return "手机报告 CarPlay 暂不可用";
        if(wireless=="disconnected")return "投屏会话已断开";
        return "正在连接已配对的 iPhone";
    }
    bool confirming() const {return pairing.size()==6 && pairing.at(0).isDigit();}
    bool identityAvailable() const {
        return access("/etc/t113-mfi/identity.pk8",R_OK)==0 &&
               access("/etc/t113-mfi/certificate.p7b",R_OK)==0;
    }
    bool wirelessBusy() const {
        return !wireless.isEmpty() && wireless!="disconnected" &&
               wireless!="failed" && wireless!="unavailable";
    }
    bool canReopenDiscovery() const {
        return !confirming() && !wirelessBusy() &&
               (pairing.isEmpty() || pairing=="paired-only" ||
                pairing=="discovery-failed" || discoveryFailed);
    }
    QString demoLabel() const {
        if(demoState=="starting")return "正在准备无线演示";
        if(demoState=="bluetooth-unavailable")return "蓝牙尚未就绪";
        if(demoState=="wifi-unavailable")return "无线网络尚未就绪";
        if(demoState=="hotspot-failed")return "演示网络未能启动";
        return {};
    }
    QString carplayLabel() const {
        if(confirming())return "请核对并确认配对码";
        if(!wireless.isEmpty())return wirelessLabel();
        if(!demoLabel().isEmpty())return demoLabel();
        if(!identityReady)return "演示设备尚未初始化";
        if(pairing=="paired-only")return "发现已超时 · 点击重开";
        if(pairing=="discovery-failed" || discoveryFailed)return "蓝牙发现未开启";
        if(pairing=="ready")return "等待 iPhone 配对";
        if(pairing=="confirmed" || pairing=="connected")return "等待手机接续 CarPlay";
        return "尚未连接 iPhone";
    }
    void requestDiscovery() {
        if(preview || syncWirelessDisplay() || wirelessOwnsDisplay || confirming() || wirelessBusy())return;
        if(discovery.state()==QProcess::NotRunning){
            pairing.clear();discoveryFailed=false;
            discovery.start("/usr/bin/t113-discover",QStringList{});
        }else if(discovery.state()==QProcess::Running){
            // Only called for an explicit page/action event, never the timer.
            int fd=::open("/run/t113-pair/reopen",O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC|O_NOFOLLOW,0600);
            if(fd>=0){
                if(fchmod(fd,0600))status="无法请求蓝牙发现";
                else status.clear();
                ::close(fd);
            }else status="无法请求蓝牙发现";
        }
    }
    QTimer refresh;
    bool preview=false, usb=false, streaming=false, fullHD=true;
    bool identityReady=false, discoveryFailed=false;
    int focus=-1, page=-1;
    QString ip, phone, status, previousMinute;
    QByteArray input, logBuf;
    bool active() const {return player.state()!=QProcess::NotRunning;}
    void home(QPainter &p) {
        p.drawPixmap(0,0,scene);
        p.save();
        p.translate(86,58);
        p.setPen(Qt::NoPen);
        p.setBrush(mint);
        p.drawPolygon(QPolygonF({{0,42},{24,0},{41,0},{17,42}}));
        p.setBrush(Qt::white);
        p.drawPolygon(QPolygonF({{26,42},{44,10},{61,42},{46,42},{43,36},{40,42}}));
        p.restore();
        label(p,{165,42,320,72},"Dshan Drive",36,Qt::white,Qt::AlignLeft,true);
        QString net=ip.isEmpty()?"网络未连接":ip;
        p.setPen(stroke(pale,3)); p.setBrush(Qt::NoBrush);
        for(int k=0;k<3;k++) p.drawRoundedRect(1408+k*11,88-k*8,3,2+k*8,1,1);
        if(ip.isEmpty()) p.drawLine(1405,63,1438,95);
        label(p,{1456,47,233,60},net,25,pale);
        p.setPen(QPen(QColor(255,255,255,90),1));
        p.drawLine(1639,60,1639,96);
        if(focus==4) box(p,{1660,34,188,86},34,QColor(255,255,255,25),mint,2);
        p.setPen(stroke(Qt::white,3)); p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPoint(1703,78),16,16);
        p.drawLine(1703,76,1703,86); p.drawPoint(1703,70);
        label(p,{1736,45,115,63},"系统信息",24);
        QDateTime dt=preview ? QDateTime(QDate(2026,12,14),QTime(18,36)) : QDateTime::currentDateTimeUtc().addSecs(8*3600);
        bool synced=dt.date().year()>=2026;
        QString clock= synced ? dt.toString("HH:mm") : "--:--";
        QString date= synced ? dt.toString("M 月 d 日   ")+"星期"+QString("一二三四五六日").mid(dt.date().dayOfWeek()-1,1) : "等待校时";
        label(p,{71,190,830,251},clock,198,Qt::white,Qt::AlignLeft,false,clockFamily);
        label(p,{98,442,760,66},date,36,QColor("#e0ebf9"));
        label(p,{90,670,300,78},"手机互联",44,Qt::white,Qt::AlignLeft,true);
        p.setBrush(!ip.isEmpty()?mint:QColor("#9eb2c9")); p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(330,714),6,6);
        const QString state=carplayLabel();
        label(p,{352,684,580,58},state,26,pale);
        for (int i=0;i<4;i++) {
            QRect r=card(i);
            QLinearGradient g(r.topLeft(),r.bottomRight());
            g.setColorAt(0,QColor(56,78,105,204)); g.setColorAt(1,QColor(12,24,41,219));
            if(focus==i) g.setColorAt(0,QColor(40,114,115,234));
            box(p,r,33,g,focus==i?mint:QColor(195,221,250,62),focus==i?3:1);
            symbol(p,i,r.x()+30,r.y()+28,72);
            int x=r.right()-48, y=r.top()+49;
            p.setPen(stroke(QColor(220,236,253,190),3));
            p.drawLine(x-10,y+10,x+9,y-9);
            p.drawLine(x+9,y-9,x+9,y+8); p.drawLine(x+9,y-9,x-8,y-9);
            label(p,r.adjusted(29,106,-10,-48),names[i],35,Qt::white,Qt::AlignLeft,true);
            label(p,r.adjusted(31,157,-18,-15),
                i==0?carplayLabel():i==1?(usb?"USB 接收盒已接入":"通过接收盒连接"):i==2?"局域网连接  ·  v1":"暂未接入",24,pale);
        }
    }
    void dialog(QPainter &p) {
        p.fillRect(logicalRect,QColor(1,9,19,183));
        box(p,{484,237,952,606},42,QColor("#142237"),QColor("#415673"));
        p.setPen(stroke(pale,4));
        p.drawLine(1343,293,1366,316);p.drawLine(1343,316,1366,293);
        if(page<4) symbol(p,page,562,304,80);
        label(p,{page==4?562.:668.,302,620,78},page==4?"系统信息":names[page],45,Qt::white,Qt::AlignLeft,true);
        if(page==2) {
            label(p,{564,412,330,52},"手机 IPv4 地址",28,pale);
            box(p,{564,480,319,82},19,QColor("#0a172b"),QColor("#526783"));
            label(p,{583,484,294,73},phone.isEmpty()?"请输入地址":phone,29,phone.isEmpty()?pale:Qt::white);
            label(p,{564,569,351,76},status.isEmpty()?"请连接同一局域网":status,22,mint);
            for(int k=0;k<12;k++){
                QRect r=keyRect(k);
                box(p,r,20,QColor("#243750"));
                label(p,r,k==9?".":k==10?"0":k==11?"删除":QString::number(k+1),k==11?25:34,Qt::white,Qt::AlignCenter);
            }
        } else {
            QStringList lines;
            if(page==4) {
                lines<<QString("Dshan Drive   /   T113-i     ·     %1 × %2").arg(width()).arg(height())
                     << ("本机地址     "+(ip.isEmpty()?QString("未连接"):ip));
                label(p,{565,522,300,66},"投屏分辨率",28,pale);
                for(int k=0;k<2;++k){
                    QRect area(925+k*220,522,210,66);
                    bool chosen=fullHD==(k==0);
                    box(p,area,18,QColor("#243750"),chosen?mint:Qt::transparent,2);
                    label(p,area,k?"720p30":"1080p30",25,chosen?mint:pale,Qt::AlignCenter);
                }
            }
            else if(page==0) {
                if(confirming()) {
                    lines<<"请核对 iPhone 上的蓝牙配对码"<<pairing<<"两个屏幕的数字相同才确认配对";
                } else if(!wireless.isEmpty()) {
                    lines<<wirelessLabel()<<"设备名称   T113i-Drive"<<"请保持 iPhone 的 Wi-Fi 与蓝牙开启";
                } else if(!demoLabel().isEmpty()) {
                    lines<<demoLabel()
                         <<(demoState=="starting"?"请稍候，再选择 T113i-Drive":"请检查设备连接与供电")
                         <<(demoState=="starting"?"完成后可在 iPhone 的 CarPlay 中连接":"若仍未恢复，请联系维护人员");
                } else if(!identityReady) {
                    lines<<"演示设备尚未初始化"<<"当前仅能发现与配对"
                         <<"请联系维护人员完成设备初始化";
                } else if(pairing=="paired-only") {
                    lines<<"新手机发现窗口已超时"<<"已配对手机仍可尝试连接"
                         <<"点击下方按钮重新开放 5 分钟";
                } else if(pairing=="discovery-failed" || discoveryFailed) {
                    lines<<"蓝牙发现未能开启"<<"请检查蓝牙服务是否就绪"
                         <<"点击下方按钮重试";
                } else if(pairing=="confirmed" || pairing=="auth-needed") {
                    lines<<"已确认蓝牙配对请求"<<"等待手机继续 CarPlay 连接"<<"尚未建立视频会话";
                } else if(pairing=="connected") {
                    lines<<"蓝牙通道已接入"<<"等待手机建立 CarPlay 会话"
                         <<"设备名称   T113i-Drive";
                } else if(pairing=="ready"){
                    lines<<"iPhone   ·   设置  /  通用  /  CarPlay 车载"
                         <<"在可用车辆中选择   T113i-Drive"
                         <<"核对两端配对码后确认连接";
                } else {
                    lines<<"蓝牙发现尚未就绪"<<"开启后 5 分钟内可配对"
                         <<(status.isEmpty()?"设备名称   T113i-Drive":status);
                }
            }
            else if(page==3) lines<<"当前固件尚未接入 ICCOA Carlink。"<<"可通过 CarLife v1 尝试局域网连接。";
            else lines<< (usb?"已检测到 USB 接收盒。":"将兼容的 AutoKit 接收盒接到电脑。")
                      << (usb?"请按接收盒说明连接手机。":"用 USB3 连接电脑，开启 ADB 后运行转发脚本。")
                      << (status.isEmpty()?"手机配对和协议支持取决于接收盒。":status);
            for(int j=0;j<lines.size();j++)
                label(p,{565,402.+j*57,800,55},lines[j],28,j==2&&!status.isEmpty()?mint:pale);
        }
        QRect r=actionRect(page);
        box(p,r,27,mint);
        label(p,r,page==0?(confirming()?"确认配对":canReopenDiscovery()?"重新开启蓝牙发现":"返回首页"):page>=3?"返回首页":active()?"停止连接":page==2?"连接手机":usb?"连接接收盒":"等待电脑转发",32,QColor("#0a2930"),Qt::AlignCenter,true);
    }
    void processLog() {
        logBuf+=player.readAll();
        int pos;
        while((pos=logBuf.indexOf('\n'))>=0){
            QByteArray line=logBuf.left(pos); logBuf.remove(0,pos+1);
            if(line.contains("Waiting for ADB")) status="等待电脑转发";
            if(line.contains("Bluetooth name:")) status="蓝牙名称  "+QString::fromUtf8(line.mid(15)).trimmed().left(28);
            if(line.contains("Phone mode")||line.contains("encoder started")) status="等待视频";
            if(line.contains("NAL units submitted")) streaming=true;
            if(line.contains("Phone disconnected")) {streaming=false;status="手机已断开";}
            if(line.contains("version rejected")) status="版本不兼容";
            if(line.contains("authentication")) status="需要厂商认证";
            if(line.contains("timed out")) status="连接超时";
        }
        if(logBuf.size()>4096) logBuf.clear();
        if(!streaming) requestUiUpdate();
    }
    void stop() {
        if(active()){
            player.terminate();
            if(!player.waitForFinished(1800)) {player.kill();player.waitForFinished(1000);}
        }
        streaming=false;
    }
    void openPage(int n) {
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        stop(); status.clear(); focus=-1; page=n;
        if(page==0 && !preview){
            // Refresh before an explicit action so a newly arriving pairing
            // request or media session takes priority over reopening visibility.
            wireless=wirelessState();pairing=readValue("/run/t113-pair/state");
            requestDiscovery();
        }
        requestUiUpdate();
    }
    void activate(){
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        if(page<0){openPage(focus<0?0:focus);return;}
        if(page==0){
            if(confirming() && readValue("/run/t113-pair/state")==pairing) {
                QFile marker("/run/t113-pair/ok");
                if(marker.open(QIODevice::WriteOnly))marker.close();
            } else if(canReopenDiscovery()) {requestDiscovery();requestUiUpdate();}
            else openPage(-1);
            return;
        }
        if(page>=3){openPage(-1);return;}
        if(active()){stop();status="已停止";requestUiUpdate();return;}
        QStringList args;
        if(page==2){
            QHostAddress addr(phone);
            if(addr.protocol()!=QAbstractSocket::IPv4Protocol || addr.toString()!=phone ||
               addr.isLoopback() || addr.isMulticast() || addr==QHostAddress::AnyIPv4 || addr==QHostAddress::Broadcast){
                status="请检查 IP 地址";requestUiUpdate();return;
            }
            args<<"--carlife"<<phone;
        } else args<<(usb?"--usb":"--relay");
        if(!fullHD) args<<"--720p";
        status="正在连接";logBuf.clear();
        const QString device=qEnvironmentVariable("M238_TOUCH");
        if(device.startsWith("/dev/input/event")) args<<device;
        player.start("/usr/bin/m238-projection",args);
        requestUiUpdate();
    }
    void digit(QString s) {
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        if(page!=2 || active()) return;
        if(s=="del") phone.chop(1);
        else if(phone.size()<15 && s.size()==1 && QString("0123456789.").contains(s)) phone+=s;
        status.clear();requestUiUpdate();
    }
    void command(QString s) {
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        if(s=="home"||s=="back") openPage(-1);
        else if((s=="720p"||s=="1080p")&&!active()){fullHD=s=="1080p";requestUiUpdate();}
        else if(s=="ok") activate();
        else if(s=="left"||s=="right"){
            if(page<0) focus=focus<0?0:(focus+(s=="left"?4:1))%5;
            else if(page==4) fullHD=s=="left";
            requestUiUpdate();
        }else if(s.startsWith("ip ") && page==2 && !active()){
            phone=s.mid(3,15);status.clear();requestUiUpdate();
        }else {
            int idx=QStringList({"carplay","auto","carlife","iccoa","info"}).indexOf(s);
            if(idx>=0) openPage(idx);
            else digit(s);
        }
    }
protected:
    void paintEvent(QPaintEvent *) override {
        if(syncWirelessDisplay() || wirelessOwnsDisplay)return;
        QPainter p(this);p.fillRect(rect(),QColor("#030b16"));
        QRectF area=uiViewport();
        p.translate(area.topLeft());p.scale(area.width()/1920.,area.height()/1080.);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        home(p); if(page>=0) dialog(p);
    }
    bool event(QEvent *event) override {
        // setUpdatesEnabled(true) queues a redraw. Recheck at delivery, so a
        // reconnect between the timer and that queued event cannot paint Qt.
        if((event->type()==QEvent::UpdateRequest || event->type()==QEvent::Paint) &&
           (syncWirelessDisplay() || wirelessOwnsDisplay)){
            event->accept();return true;
        }
        if(event->type()==QEvent::TouchBegin || event->type()==QEvent::TouchUpdate ||
           event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel){
            auto touch=static_cast<QTouchEvent *>(event);
            if(event->type()==QEvent::TouchBegin){
                qtTouchSequence=true;primaryTouchId=-1;
                if(!touch->touchPoints().isEmpty()){
                    const auto &point=touch->touchPoints().first();
                    primaryTouchId=point.id();pointerDown(point.pos());
                }
            }else{
                for(const auto &point:touch->touchPoints())if(point.id()==primaryTouchId){
                    if(point.state()==Qt::TouchPointReleased){pointerUp(point.pos());primaryTouchId=-1;}
                    else moveWirelessPointer(point.pos());
                    break;
                }
            }
            if(event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel){
                releaseWirelessPointer();primaryTouchId=-1;qtTouchSequence=false;
            }
            touch->accept();return true;
        }
        if(event->type()==QEvent::WindowDeactivate || event->type()==QEvent::Hide)
            releaseWirelessPointer();
        return QWidget::event(event);
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->source()!=Qt::MouseEventNotSynthesized || qtTouchSequence || e->button()!=Qt::LeftButton)return;
        pointerDown(e->localPos());e->accept();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(e->source()!=Qt::MouseEventNotSynthesized || qtTouchSequence || !(e->buttons()&Qt::LeftButton))return;
        moveWirelessPointer(e->localPos());e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->source()!=Qt::MouseEventNotSynthesized || qtTouchSequence || e->button()!=Qt::LeftButton)return;
        pointerUp(e->localPos());e->accept();
    }
    void keyPressEvent(QKeyEvent *e) override{
        switch(e->key()){
        case Qt::Key_Left:command("left");break;
        case Qt::Key_Right:command("right");break;
        case Qt::Key_Escape:command("home");break;
        case Qt::Key_Backspace:command(page==2?"del":"back");break;
        case Qt::Key_Return:case Qt::Key_Enter:command("ok");break;
        default:digit(e->text());
        }
    }
public:
    Drive(const QString &assets,bool sample,QSize previewSize=logicalSize):preview(sample) {
        setWindowFlags(Qt::FramelessWindowHint);
        setAttribute(Qt::WA_AcceptTouchEvents);
        setAttribute(Qt::WA_OpaquePaintEvent);
        QSize physical=sample?previewSize:QGuiApplication::primaryScreen()->geometry().size();
        if(physical.width()<160 || physical.height()<120)qFatal("Invalid display dimensions");
        setFixedSize(physical);
        fprintf(stderr,"Drive display %dx%d; UI 1920x1080; CarPlay input full-screen\n",width(),height());
        QImage image(assets+"/alpine.png");
        if(image.isNull()) qFatal("No wallpaper");
        scene=QPixmap::fromImage(image.scaled(logicalSize,Qt::IgnoreAspectRatio,Qt::SmoothTransformation));
        QPainter p(&scene);
        QLinearGradient shade(0,0,0,1080);
        shade.setColorAt(0,QColor(3,14,34,115));shade.setColorAt(.30,QColor(3,14,34,0));
        shade.setColorAt(.56,QColor(5,12,24,0));shade.setColorAt(.9,QColor(5,12,24,181));
        shade.setColorAt(1,QColor(5,12,24,226));p.fillRect(logicalRect,shade); p.end();
        player.setProcessChannelMode(QProcess::MergedChannels);
        connect(&player,&QProcess::readyRead,this,[this]{processLog();});
        connect(&player,&QProcess::errorOccurred,this,[this](QProcess::ProcessError){
            status="无法启动接收程序";requestUiUpdate();
        });
        connect(&player,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[this](int rc,QProcess::ExitStatus){
            processLog();streaming=false;
            if(!rc) status="连接已结束";
            else if(status!="版本不兼容"&&status!="需要厂商认证"&&status!="连接超时") status="连接失败，请检查设备";
            requestUiUpdate();
        });
        connect(&discovery,&QProcess::errorOccurred,this,[this](QProcess::ProcessError){
            discoveryFailed=true;requestUiUpdate();
        });
        connect(&discovery,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[this](int rc,QProcess::ExitStatus){
            discoveryFailed=rc!=0;requestUiUpdate();
        });
        if(preview) return;
        int fd;
        unlink(fifo);
        if(mkfifo(fifo,0600)<0 || (fd=::open(fifo,O_RDWR|O_NONBLOCK|O_CLOEXEC))<0) qFatal("Control FIFO unavailable");
        auto notifier=new QSocketNotifier(fd,QSocketNotifier::Read,this);
        connect(notifier,&QSocketNotifier::activated,this,[this,fd](int){
            char buf[256]; int n=::read(fd,buf,sizeof(buf));
            if(n>0)input.append(buf,n);
            int end;
            while((end=input.indexOf('\n'))>=0){
                command(QString::fromLatin1(input.left(end)).trimmed());input.remove(0,end+1);
            }
            if(input.size()>256)input.clear();
        });
        ip=address();usb=adapterFound();wireless=wirelessState();identityReady=identityAvailable();
        demoState=readValue("/run/t113-demo/state");
        connect(&refresh,&QTimer::timeout,this,[this]{
            if(quitRequested){qApp->quit();return;}
            const QString previousWireless=wireless;
            if(syncWirelessDisplay())return;
            if(wirelessOwnsDisplay){
                wirelessOwnsDisplay=false;
                setUpdatesEnabled(true);
                fprintf(stderr,"CarPlay released display; Qt menu drawing resumed\n");
            }
            if(streaming)return;
            QString minute=QDateTime::currentDateTimeUtc().toString("yyyyMMddhhmm");
            QString now=address();bool found=adapterFound();
            if(previousWireless!=wireless)requestUiUpdate();
            QString next=readValue("/run/t113-pair/state");
            if(next!=pairing){pairing=next;if(confirming())page=0;requestUiUpdate();}
            bool available=identityAvailable();
            if(available!=identityReady){identityReady=available;requestUiUpdate();}
            QString demo=readValue("/run/t113-demo/state");
            if(demo!=demoState){demoState=demo;requestUiUpdate();}
            if(ip!=now||found!=usb||minute!=previousMinute){
                previousMinute=minute;ip=now;usb=found;requestUiUpdate();
            }
        });
        refresh.start(500);
        // A UI restart must preserve an already streaming wireless session.
        if(!syncWirelessDisplay())openPage(0);
    }
    ~Drive() override {releaseWirelessPointer();closeWirelessInput();stop(); if(discovery.state()!=QProcess::NotRunning){discovery.terminate();discovery.waitForFinished(2000);} if(!preview)unlink(fifo);}
    bool capture(const QString &out) {
        auto snap=[&](const QString &file){return grab().save(out+"/"+file+".png");};
        if(!snap("home"))return false;
        QRectF viewport=uiViewport();
        QPointF physicalCard(viewport.left()+card(0).center().x()*viewport.width()/1920.,
                             viewport.top()+card(0).center().y()*viewport.height()/1080.);
        QMouseEvent click(QEvent::MouseButtonPress,physicalCard,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(this,&click);
        if(page!=0||!snap("carplay"))return false;
        if(wirelessPosition(QPointF(0,0))!=QPoint(0,0) ||
           wirelessPosition(QPointF(width()-1,height()-1))!=QPoint(1919,1079))return false;
        command("home");command("carlife");command("ip 192.168.1.50");
        if(page!=2||!snap("carlife"))return false;
        command("ip 300.1.2.3");command("ok");
        if(status!="请检查 IP 地址"||active())return false;
        command("iccoa");if(!snap("iccoa"))return false;
        command("info");command("right");
        if(fullHD)return false;
        command("1080p");return fullHD && snap("info");
    }
};

int main(int argc,char **argv) {
    QApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents,false);
    QApplication app(argc,argv);
    bool sample=(argc==4 || argc==5) && QByteArray(argv[1])=="--preview";
    QSize previewSize=logicalSize;
    if(sample && argc==5){
        auto fields=QString::fromLatin1(argv[4]).split('x');
        bool validWidth=false,validHeight=false;
        int w=fields.value(0).toInt(&validWidth),h=fields.value(1).toInt(&validHeight);
        if(fields.size()!=2 || !validWidth || !validHeight || w<160 || h<120 || w>4096 || h>4096)
            qFatal("Preview dimensions must be WIDTHxHEIGHT, between 160x120 and 4096x4096");
        previewSize=QSize(w,h);
    }
    QString assets=sample?QString::fromLocal8Bit(argv[2]):QString("/usr/share/m238-drive");
    auto load=[&](QString file){
        int id=QFontDatabase::addApplicationFont(assets+"/"+file);
        if(id<0) qFatal("Missing UI font");
        return QFontDatabase::applicationFontFamilies(id).first();
    };
    family=load("DriveSC.ttf");clockFamily=load("Clock.ttf");
    signal(SIGTERM,[](int){quitRequested=1;});
    signal(SIGPIPE,SIG_IGN);
    Drive window(assets,sample,previewSize);
    if(sample)return window.capture(argv[3])?0:1;
    window.showFullScreen();
    return app.exec();
}
