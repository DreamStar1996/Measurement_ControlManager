#ifndef SOFTWARE_DATASTORAGE_H
#define SOFTWARE_DATASTORAGE_H

#include <QWidget>

namespace Ui {
class Software_DataStorage;
}

class Software_DataStorage : public QWidget
{
    Q_OBJECT

public:
    explicit Software_DataStorage(QWidget *parent = nullptr);
    ~Software_DataStorage();

private:
    Ui::Software_DataStorage *ui;
};

#endif // SOFTWARE_DATASTORAGE_H
