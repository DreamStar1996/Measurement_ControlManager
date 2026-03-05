#ifndef SOFTWARE_PARAMETERCONFIG_H
#define SOFTWARE_PARAMETERCONFIG_H

#include <QWidget>

namespace Ui {
class Software_ParameterConfig;
}

class Software_ParameterConfig : public QWidget
{
    Q_OBJECT

public:
    explicit Software_ParameterConfig(QWidget *parent = nullptr);
    ~Software_ParameterConfig();

private:
    Ui::Software_ParameterConfig *ui;
};

#endif // SOFTWARE_PARAMETERCONFIG_H
