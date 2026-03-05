#ifndef SOFTWARE_DOCUMENTATIONMANAGEMENT_H
#define SOFTWARE_DOCUMENTATIONMANAGEMENT_H

#include <QWidget>

namespace Ui {
class Software_DocumentationManagement;
}

class Software_DocumentationManagement : public QWidget
{
    Q_OBJECT

public:
    explicit Software_DocumentationManagement(QWidget *parent = nullptr);
    ~Software_DocumentationManagement();

private:
    Ui::Software_DocumentationManagement *ui;
};

#endif // SOFTWARE_DOCUMENTATIONMANAGEMENT_H
