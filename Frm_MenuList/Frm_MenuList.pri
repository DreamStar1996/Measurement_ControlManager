INCLUDEPATH += $$PWD/Frm_PopulationComposition
include ($$PWD/Frm_PopulationComposition/Frm_PopulationComposition.pri)

INCLUDEPATH += $$PWD/Frm_WorkPrincipe
include ($$PWD/Frm_WorkPrincipe/Frm_WorkPrincipe.pri)

INCLUDEPATH += $$PWD/Frm_SoftwareDesign
include ($$PWD/Frm_SoftwareDesign/Frm_SoftwareDesign.pri)

INCLUDEPATH += $$PWD/Frm_BoardInformation
include ($$PWD/Frm_BoardInformation/Frm_BoardInformation.pri)

INCLUDEPATH += $$PWD/Frm_OtherTool
include ($$PWD/Frm_OtherTool/Frm_OtherTool.pri)

FORMS += \
    $$PWD/Frm_IndexPage.ui \
    $$PWD/Frm_Malfunction.ui \
    $$PWD/Frm_ProjectList.ui

HEADERS += \
    $$PWD/Frm_IndexPage.h \
    $$PWD/Frm_Malfunction.h \
    $$PWD/Frm_ProjectList.h \
    $$PWD/MalfunctionEditDialog.h \
    $$PWD/ProjectEditDialog.h

SOURCES += \
    $$PWD/Frm_IndexPage.cpp \
    $$PWD/Frm_Malfunction.cpp \
    $$PWD/Frm_ProjectList.cpp \
    $$PWD/MalfunctionEditDialog.cpp \
    $$PWD/ProjectEditDialog.cpp
