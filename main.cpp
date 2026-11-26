#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "core/PlantEnums.h"
#include "core/TelemetryData.h"
#include "core/MixDesign.h"
#include "core/BatchData.h"
#include "controller/PlantController.h"
#include <QDebug>



int main(int argc, char *argv[]) {


    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Basic");

    qRegisterMetaType<EquipmentState>("EquipmentState");
    qRegisterMetaType<PlantHealthState>("PlantHealthState");
    qRegisterMetaType<PlantRunState>("PlantRunState");
    qRegisterMetaType<PlantTelemetry>("PlantTelemetry");
    qRegisterMetaType<RecipeStatus>("RecipeStatus");
    qRegisterMetaType<MixDesign>("MixDesign");
    qRegisterMetaType<BatchState>("BatchState");
    qRegisterMetaType<BatchJob>("BatchJob");

    QQmlApplicationEngine engine;

    PlantController plantController;
    engine.rootContext()->setContextProperty("plantController", &plantController);


    qDebug() << "PlantController address:" << &plantController;
    qDebug() << "QML context property:"
             << engine.rootContext()->contextProperty("plantController");


    engine.loadFromModule("RmcPlantAutomation", "Main");
    return app.exec();


}