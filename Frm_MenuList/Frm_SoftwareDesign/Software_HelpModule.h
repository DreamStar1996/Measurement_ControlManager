#ifndef SOFTWARE_HELPMODULE_H
#define SOFTWARE_HELPMODULE_H

#include <QWidget>

namespace Ui {
class Software_HelpModule;
}

class Software_HelpModule : public QWidget
{
    Q_OBJECT

public:
    explicit Software_HelpModule(QWidget *parent = nullptr);
    ~Software_HelpModule();

private:
    Ui::Software_HelpModule *ui;
};

#endif // SOFTWARE_HELPMODULE_H
