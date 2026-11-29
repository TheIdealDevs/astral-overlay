#pragma once

#include <optional>

#include <QMainWindow>
#include <QTimer>

#include "i2c_device.hpp"
#include "monitor.hpp"

class QLabel;
class QTableWidget;

namespace astral
{

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void start();
    void poll();

    std::optional<I2cDevice> m_device;
    QTimer m_timer;
    QTableWidget* m_table{};
    QLabel* m_footer{};
    monitor::Config m_config;
};

} // namespace astral
