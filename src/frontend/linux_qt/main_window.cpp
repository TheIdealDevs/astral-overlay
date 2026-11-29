#include "main_window.hpp"

#include <algorithm>
#include <format>

#include <QColor>
#include <QHeaderView>
#include <QLabel>
#include <QString>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "discovery.hpp"
#include "it8915.hpp"

namespace astral
{

namespace
{

QColor colorFor(double amps, const monitor::Config& config)
{
    if (amps >= config.critAmps)
    {
        return QColor("#e53935");
    }
    if (amps >= config.warnAmps)
    {
        return QColor("#fb8c00");
    }
    return QColor("#43a047");
}

QString formatNumber(double value, int precision)
{
    return QString::fromStdString(std::format("{:.{}f}", value, precision));
}

void setError(QLabel* label, const std::string& message)
{
    label->setText(
        QString("<span style=\"color:#e53935\">%1</span>").arg(QString::fromStdString(message)));
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);

    m_table = new QTableWidget(static_cast<int>(it8915::pinCount), 4, central);
    m_table->setHorizontalHeaderLabels({tr("Pin"), tr("Volts"), tr("Amps"), tr("Watts")});
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    for (int row = 0; row < static_cast<int>(it8915::pinCount); ++row)
    {
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
    }

    m_footer = new QLabel(central);
    layout->addWidget(m_table);
    layout->addWidget(m_footer);
    setCentralWidget(central);

    m_footer->setText(tr("Probing i2c buses..."));
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::poll);
    start();

    m_table->resizeRowsToContents();
    int tableHeight = m_table->horizontalHeader()->sizeHint().height() + 2 * m_table->frameWidth();
    for (int row = 0; row < static_cast<int>(it8915::pinCount); ++row)
    {
        tableHeight += m_table->rowHeight(row);
    }
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setFixedHeight(tableHeight);
    setFixedSize(420, sizeHint().height());
}

void MainWindow::start()
{
    const auto bus = findIt8915();
    if (!bus)
    {
        setError(m_footer, bus.error());
        return;
    }

    auto device = I2cDevice::open(bus->number, it8915::address);
    if (!device)
    {
        setError(m_footer, device.error());
        return;
    }

    m_device = std::move(*device);
    m_timer.start(1000);
}

void MainWindow::poll()
{
    if (!m_device)
    {
        return;
    }

    const auto readings = it8915::read(*m_device);
    if (!readings)
    {
        setError(m_footer, readings.error());
        return;
    }

    double totalAmps = 0.0;
    double totalWatts = 0.0;
    double minAmps = readings->front().amps;
    double maxAmps = readings->front().amps;

    for (int row = 0; row < static_cast<int>(readings->size()); ++row)
    {
        const it8915::PinReading& pin = readings->at(static_cast<std::size_t>(row));
        totalAmps += pin.amps;
        totalWatts += pin.watts();
        minAmps = std::min(minAmps, pin.amps);
        maxAmps = std::max(maxAmps, pin.amps);

        m_table->setItem(row, 1, new QTableWidgetItem(formatNumber(pin.volts, 3)));
        auto* ampsItem = new QTableWidgetItem(formatNumber(pin.amps, 2));
        ampsItem->setForeground(colorFor(pin.amps, m_config));
        m_table->setItem(row, 2, ampsItem);
        m_table->setItem(row, 3, new QTableWidgetItem(formatNumber(pin.watts(), 2)));
    }

    const double spread = maxAmps - minAmps;
    const QString spreadText = formatNumber(spread, 2);
    const QString decorated =
        spread > m_config.imbalanceAmps
            ? QString("<span style=\"color:#e53935\">%1</span>").arg(spreadText)
            : spreadText;
    m_footer->setText(
        QString("<span>Total %1 A &nbsp;|&nbsp; %2 W &nbsp;|&nbsp; Spread %3 A</span>")
            .arg(formatNumber(totalAmps, 2), formatNumber(totalWatts, 2), decorated));
}

} // namespace astral
