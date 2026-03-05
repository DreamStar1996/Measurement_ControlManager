#ifndef SOFTWARE_COMMUNICATIONINTERFACECONFIG_H
#define SOFTWARE_COMMUNICATIONINTERFACECONFIG_H

#include <QWidget>

namespace Ui {
class Software_CommunicationInterfaceConfig;
}

class Software_CommunicationInterfaceConfig : public QWidget
{
    Q_OBJECT

public:
    explicit Software_CommunicationInterfaceConfig(QWidget *parent = nullptr);
    ~Software_CommunicationInterfaceConfig();

private:
    Ui::Software_CommunicationInterfaceConfig *ui;
};

#endif // SOFTWARE_COMMUNICATIONINTERFACECONFIG_H
