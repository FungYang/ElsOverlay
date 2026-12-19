#include "specialcooldownoverlay.h"

#include "globalkeyboard.h"
#include "overlayroot.h"
#include "specialcooldownmanager.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QtMath>

#include <functional>


    namespace
{

    class SpecialCooldownWidget : public QWidget
    {



    public slots:
       void setTransparency(
           int value
           )
        {
            m_transparency =
                qBound(
                    0,
                    value,
                    255
                    );

            update();
        }
    public:

        enum class ResizeCorner
        {
            None,
            TopLeft,
            TopRight,
            BottomLeft,
            BottomRight
        };


        SpecialCooldownWidget(
            const SpecialCooldownConfiguration &configuration,
            QWidget *parent
            )
            : QWidget(parent),
            m_configuration(configuration)
        {
            setWindowFlags(
                Qt::Tool |
                Qt::FramelessWindowHint |
                Qt::WindowStaysOnTopHint
                );


            setAttribute(
                Qt::WA_TranslucentBackground,
                true
                );


            setAttribute(
                Qt::WA_NoSystemBackground,
                true
                );


            setMouseTracking(
                true
                );


            setMinimumSize(
                30,
                30
                );


            setAutoFillBackground(
                false
                );


            m_pixmap =
                QPixmap(
                    m_configuration.imagePath
                    );
        }


        SpecialCooldownConfiguration configuration() const
        {
            return m_configuration;
        }



        void setConfiguration(
            const SpecialCooldownConfiguration &configuration
            )
        {
            m_configuration =
                configuration;


            m_pixmap =
                QPixmap(
                    m_configuration.imagePath
                    );


            move(
                m_configuration.position
                );


            resize(
                m_configuration.size
                );


            update();
        }


        void setRemainingMilliseconds(
            int milliseconds
            )
        {
            m_remainingMilliseconds =
                qMax(
                    0,
                    milliseconds
                    );


            update();
        }


        void setActive(
            bool active
            )
        {
            m_active =
                active;


            update();
        }


        bool isActive() const
        {
            return m_active;
        }


        std::function<void(
            const QPoint &,
            const QSize &
            )> geometryChanged;


        std::function<void()> interactionStarted;


    protected:

        void paintEvent(
            QPaintEvent *
            ) override
        {
            QPainter painter(this);


            painter.setRenderHint(
                QPainter::Antialiasing,
                true
                );


            painter.setRenderHint(
                QPainter::SmoothPixmapTransform,
                true
                );


            const QRect imageRect =
                rect().adjusted(
                    3,
                    3,
                    -3,
                    -3
                    );


            // ========================================================
            // IMMAGINE + BORDO
            // ========================================================

            painter.save();

            painter.setOpacity(
                m_transparency / 255.0
                );


            if(!m_pixmap.isNull())
            {
                painter.drawPixmap(
                    imageRect,
                    m_pixmap
                    );
            }


            painter.setPen(
                QPen(
                    Qt::white,
                    1
                    )
                );


            painter.drawRect(
                rect().adjusted(
                    0,
                    0,
                    -1,
                    -1
                    )
                );


            painter.restore();


            // ========================================================
            // COUNTDOWN
            // ========================================================

            if(m_active)
            {
                const int seconds =
                    qCeil(
                        static_cast<double>(
                            m_remainingMilliseconds
                            ) /
                        1000.0
                        );


                const QString text =
                    QString::number(
                        seconds
                        );


                QFont font =
                    painter.font();


                font.setBold(
                    true
                    );


                int pointSize =
                    qMax(
                        12,
                        width() / 3
                        );


                while(pointSize > 8)
                {
                    font.setPointSize(
                        pointSize
                        );


                    QFontMetrics metrics(
                        font
                        );


                    QRect textRect =
                        metrics.boundingRect(
                            text
                            );


                    const int maxWidth =
                        width() -
                        8;


                    const int maxHeight =
                        height() -
                        8;


                    if(
                        textRect.width() <= maxWidth &&
                        textRect.height() <= maxHeight
                        )
                    {
                        break;
                    }


                    --pointSize;
                }


                painter.setFont(
                    font
                    );


                if(!m_active)
                {
                    painter.setPen(
                        Qt::white
                        );
                }
                else if(m_remainingMilliseconds > 3000)
                {
                    painter.setPen(
                        Qt::white
                        );
                }
                else
                {
                    painter.setPen(
                        QColor(
                            255,
                            0,
                            0
                            )
                        );
                }


                painter.drawText(
                    rect().adjusted(
                        4,
                        4,
                        -4,
                        -4
                        ),
                    Qt::AlignCenter,
                    text
                    );
            }


            // ========================================================
            // QUATTRO MANIGLIE
            // ========================================================

            painter.save();

            painter.setOpacity(
                m_transparency / 255.0
                );

            const int handleSize =
                6;


            painter.setBrush(
                Qt::white
                );


            painter.setPen(
                Qt::NoPen
                );


            painter.drawRect(
                0,
                0,
                handleSize,
                handleSize
                );


            painter.drawRect(
                width() - handleSize,
                0,
                handleSize,
                handleSize
                );


            painter.drawRect(
                0,
                height() - handleSize,
                handleSize,
                handleSize
                );


            painter.drawRect(
                width() - handleSize,
                height() - handleSize,
                handleSize,
                handleSize
                );
            painter.restore();
        }



        void mousePressEvent(
            QMouseEvent *event
            ) override
        {
            if(event->button() != Qt::LeftButton)
            {
                return;
            }


            m_resizeCorner =
                resizeCornerAt(
                    event->position().toPoint()
                    );


            if(m_resizeCorner != ResizeCorner::None)
            {
                m_resizing = true;


                m_resizeStartGlobal =
                    event->globalPosition().toPoint();


                m_resizeStartPosition =
                    pos();


                m_resizeStartSize =
                    size();


                if(interactionStarted)
                {
                    interactionStarted();
                }


                event->accept();

                return;
            }


            m_dragging = true;


            m_dragOffset =
                event->globalPosition().toPoint() -
                frameGeometry().topLeft();


            if(interactionStarted)
            {
                interactionStarted();
            }


            event->accept();
        }


        void mouseMoveEvent(
            QMouseEvent *event
            ) override
        {
            const QPoint position =
                event->position().toPoint();


            if(m_resizing)
            {
                resizeFromGlobalPosition(
                    event->globalPosition().toPoint()
                    );


                event->accept();

                return;
            }


            if(m_dragging)
            {
                const QPoint newGlobalPosition =
                    event->globalPosition().toPoint() -
                    m_dragOffset;


                move(
                    newGlobalPosition
                    );


                event->accept();

                return;
            }


            updateCursor(
                position
                );
        }


        void mouseReleaseEvent(
            QMouseEvent *event
            ) override
        {
            if(event->button() != Qt::LeftButton)
            {
                return;
            }


            m_dragging = false;

            m_resizing = false;


            m_resizeCorner =
                ResizeCorner::None;


            unsetCursor();


            notifyGeometryChanged();


            event->accept();
        }


        void leaveEvent(
            QEvent *event
            ) override
        {
            if(
                !m_dragging &&
                !m_resizing
                )
            {
                unsetCursor();
            }


            QWidget::leaveEvent(
                event
                );
        }


    private:

        SpecialCooldownConfiguration m_configuration;

        QPixmap m_pixmap;

        int m_transparency = 255;

        int m_remainingMilliseconds = 0;

        bool m_active = false;


        bool m_dragging = false;

        bool m_resizing = false;


        ResizeCorner m_resizeCorner =
            ResizeCorner::None;


        QPoint m_dragOffset;


        QPoint m_resizeStartGlobal;

        QPoint m_resizeStartPosition;


        QSize m_resizeStartSize;


        static constexpr int ResizeMargin = 10;

        static constexpr int MinimumSize = 30;


        ResizeCorner resizeCornerAt(
            const QPoint &position
            ) const
        {
            const bool left =
                position.x() <= ResizeMargin;


            const bool right =
                position.x() >=
                width() -
                    ResizeMargin;


            const bool top =
                position.y() <= ResizeMargin;


            const bool bottom =
                position.y() >=
                height() -
                    ResizeMargin;


            if(left && top)
            {
                return ResizeCorner::TopLeft;
            }


            if(right && top)
            {
                return ResizeCorner::TopRight;
            }


            if(left && bottom)
            {
                return ResizeCorner::BottomLeft;
            }


            if(right && bottom)
            {
                return ResizeCorner::BottomRight;
            }


            return ResizeCorner::None;
        }


        void updateCursor(
            const QPoint &position
            )
        {
            switch(
                resizeCornerAt(
                    position
                    )
                )
            {
            case ResizeCorner::TopLeft:
            case ResizeCorner::BottomRight:

                setCursor(
                    Qt::SizeFDiagCursor
                    );

                break;


            case ResizeCorner::TopRight:
            case ResizeCorner::BottomLeft:

                setCursor(
                    Qt::SizeBDiagCursor
                    );

                break;


            case ResizeCorner::None:

                setCursor(
                    Qt::ArrowCursor
                    );

                break;
            }
        }


        void resizeFromGlobalPosition(
            const QPoint &globalPosition
            )
        {
            const QPoint delta =
                globalPosition -
                m_resizeStartGlobal;


            const int deltaX =
                delta.x();


            const int deltaY =
                delta.y();


            int newSize =
                m_resizeStartSize.width();


            switch(m_resizeCorner)
            {
            case ResizeCorner::BottomRight:

                newSize =
                    m_resizeStartSize.width() +
                    qMax(
                        deltaX,
                        deltaY
                        );

                break;


            case ResizeCorner::BottomLeft:

                newSize =
                    m_resizeStartSize.width() +
                    qMax(
                        -deltaX,
                        deltaY
                        );

                break;


            case ResizeCorner::TopRight:

                newSize =
                    m_resizeStartSize.width() +
                    qMax(
                        deltaX,
                        -deltaY
                        );

                break;


            case ResizeCorner::TopLeft:

                newSize =
                    m_resizeStartSize.width() +
                    qMax(
                        -deltaX,
                        -deltaY
                        );

                break;


            case ResizeCorner::None:

                return;
            }


            newSize =
                qMax(
                    MinimumSize,
                    newSize
                    );


            QPoint newPosition =
                m_resizeStartPosition;


            switch(m_resizeCorner)
            {
            case ResizeCorner::TopLeft:

                newPosition.setX(
                    m_resizeStartPosition.x() +
                    m_resizeStartSize.width() -
                    newSize
                    );


                newPosition.setY(
                    m_resizeStartPosition.y() +
                    m_resizeStartSize.height() -
                    newSize
                    );

                break;


            case ResizeCorner::TopRight:

                newPosition.setY(
                    m_resizeStartPosition.y() +
                    m_resizeStartSize.height() -
                    newSize
                    );

                break;


            case ResizeCorner::BottomLeft:

                newPosition.setX(
                    m_resizeStartPosition.x() +
                    m_resizeStartSize.width() -
                    newSize
                    );

                break;


            case ResizeCorner::BottomRight:
            case ResizeCorner::None:

                break;
            }


            move(
                newPosition
                );


            resize(
                newSize,
                newSize
                );
        }


        void notifyGeometryChanged()
        {
            if(geometryChanged)
            {
                geometryChanged(
                    pos(),
                    size()
                    );
            }
        }
    };

}


// ============================================================
// CONSTRUCTOR
// ============================================================

SpecialCooldownOverlay::SpecialCooldownOverlay(
    SpecialCooldownManager *manager,
    GlobalKeyboard *keyboard,
    OverlayRoot *root,
    QWidget *parent
    )
    : QWidget(parent),
    m_manager(manager),
    m_keyboard(keyboard),
    m_root(root)
{
    /*
     * Questo widget non è più un overlay visuale.
     *
     * È solamente il controller dei cooldown.
     */


    setAttribute(
        Qt::WA_DontShowOnScreen,
        true
        );


    m_timer.setInterval(
        100
        );


    connect(
        &m_timer,
        &QTimer::timeout,
        this,
        &SpecialCooldownOverlay::updateCooldowns
        );


    if(m_keyboard)
    {
        connect(
            m_keyboard,
            &GlobalKeyboard::keyPressed,
            this,
            &SpecialCooldownOverlay::activateKey,
            Qt::QueuedConnection
            );


        connect(
            m_keyboard,
            &GlobalKeyboard::resetPressed,
            this,
            &SpecialCooldownOverlay::resetAll,
            Qt::QueuedConnection
            );
    }


    loadConfigurations();

    createWidgets();
}


// ============================================================
// LOAD
// ============================================================

void SpecialCooldownOverlay::loadConfigurations()
{
    m_states.clear();


    if(!m_manager)
    {
        return;
    }


    const QList<SpecialCooldownConfiguration> configurations =
        m_manager->configurations();


    for(
        const SpecialCooldownConfiguration &configuration :
        configurations
        )
    {
        CooldownState state;


        state.configuration =
            configuration;


        state.remainingMilliseconds =
            0;


        state.active =
            false;


        m_states.append(
            state
            );
    }
}


// ============================================================
// CREATE WIDGETS
// ============================================================

void SpecialCooldownOverlay::createWidgets()
{
    /*
     * Se i widget esistono già, li riutilizziamo.
     *
     * Questo è importante perché OverlayRoot conserva
     * i puntatori agli overlay registrati.
     */

    if(m_widgets.size() != m_states.size())
    {
        /*
         * In questa fase non ricreiamo dinamicamente la lista.
         *
         * Il numero dei cooldown configurati viene normalmente
         * definito dalla configurazione.
         *
         * Se cambia, ricostruiamo i widget mancanti.
         */

        while(
            m_widgets.size() <
            m_states.size()
            )
        {
            const int index =
                m_widgets.size();


            SpecialCooldownWidget *widget =
                new SpecialCooldownWidget(
                    m_states[index].configuration,
                    nullptr
                    );


            widget->geometryChanged =
                [this, index](
                    const QPoint &position,
                    const QSize &size
                    )
            {
                if(
                    index < 0 ||
                    index >= m_states.size()
                    )
                {
                    return;
                }


                m_states[index].configuration.position =
                    position;


                m_states[index].configuration.size =
                    size;


                if(m_manager)
                {
                    QList<SpecialCooldownConfiguration> configurations;


                    for(
                        const CooldownState &state :
                        m_states
                        )
                    {
                        configurations.append(
                            state.configuration
                            );
                    }


                    m_manager->setConfigurations(
                        configurations
                        );


                    m_manager->save();
                }
            };


            widget->interactionStarted =
                [this]()
            {
                if(!m_enabled)
                {
                    return;
                }
            };


            m_widgets.append(
                widget
                );


            if(m_root)
            {
                m_root->registerOverlay(
                    widget
                    );
            }
        }
    }


    /*
     * Aggiorniamo la configurazione dei widget esistenti.
     */

    for(
        int i = 0;
        i < m_states.size() &&
        i < m_widgets.size();
        ++i
        )
    {
        SpecialCooldownWidget *widget =
            static_cast<SpecialCooldownWidget *>(
                m_widgets[i]
                );


        if(!widget)
        {
            continue;
        }


        widget->setConfiguration(
            m_states[i].configuration
            );


        widget->setRemainingMilliseconds(
            m_states[i].remainingMilliseconds
            );


        widget->setActive(
            m_states[i].active
            );


        // ========================================================
        // VISIBILITÀ
        // ========================================================

        if(
            m_enabled &&
            m_states[i].configuration.visible
            )
        {
            widget->show();
            widget->raise();
        }
        else
        {
            widget->hide();
        }
    }
}


// ============================================================
// UPDATE WIDGETS
// ============================================================

void SpecialCooldownOverlay::updateWidgets()
{
    for(
        int i = 0;
        i < m_states.size() &&
        i < m_widgets.size();
        ++i
        )
    {
        updateWidget(
            i
            );
    }
}


// ============================================================
// UPDATE WIDGET
// ============================================================

void SpecialCooldownOverlay::updateWidget(
    int index
    )
{
    if(
        index < 0 ||
        index >= m_states.size() ||
        index >= m_widgets.size()
        )
    {
        return;
    }


    SpecialCooldownWidget *widget =
        static_cast<SpecialCooldownWidget *>(
            m_widgets[index]
            );


    if(!widget)
    {
        return;
    }


    // ========================================================
    // VISIBILITÀ
    // ========================================================

    if(
        !m_enabled ||
        !m_states[index].configuration.visible ||
        !m_root ||
        !m_root->areOverlaysVisible()
        )
    {
        widget->hide();

        return;
    }


    widget->setRemainingMilliseconds(
        m_states[index].remainingMilliseconds
        );


    widget->setActive(
        m_states[index].active
        );


    widget->show();
}


// ============================================================
// CLEAR WIDGETS
// ============================================================

void SpecialCooldownOverlay::clearWidgets()
{
    /*
     * Non distruggiamo i widget.
     *
     * Sono registrati nell'OverlayRoot e devono rimanere
     * validi per tutta la vita dell'applicazione.
     *
     * Vengono semplicemente nascosti.
     */

    for(
        QWidget *widget :
        m_widgets
        )
    {
        if(widget)
        {
            widget->hide();
        }
    }
}


// ============================================================
// ENABLED
// ============================================================

void SpecialCooldownOverlay::setEnabled(
    bool enabled
    )
{
    m_enabled =
        enabled;


    if(enabled)
    {
        loadConfigurations();

        createWidgets();


        for(
            int i = 0;
            i < m_widgets.size() &&
            i < m_states.size();
            ++i
            )
        {
            QWidget *widget =
                m_widgets[i];


            if(!widget)
            {
                continue;
            }


            if(
                m_states[i].configuration.visible
                )
            {
                widget->show();
                widget->raise();
            }
            else
            {
                widget->hide();
            }
        }


        updateWidgets();


        if(!m_timer.isActive())
        {
            m_tickClock.start();
            m_timer.start();
        }
    }
    else
    {
        m_timer.stop();


        clearWidgets();
    }
}


// ============================================================
// RESET
// ============================================================

void SpecialCooldownOverlay::resetAll()
{
    for(
        int i = 0;
        i < m_states.size();
        ++i
        )
    {
        m_states[i].remainingMilliseconds =
            0;


        m_states[i].active =
            false;


        updateWidget(
            i
            );
    }
}


// ============================================================
// ACTIVATE KEY
// ============================================================

void SpecialCooldownOverlay::activateKey(
    int key
    )
{
    if(!m_enabled)
    {
        return;
    }


    for(
        int i = 0;
        i < m_states.size();
        ++i
        )
    {
        const SpecialCooldownConfiguration &configuration =
            m_states[i].configuration;


        // ========================================================
        // NASCOSTO = NON ATTIVO
        // ========================================================

        if(!configuration.visible)
        {
            continue;
        }


        if(
            !configuration.acceptedKeys.contains(
                key
                )
            )
        {
            continue;
        }

        // If this cooldown is already running, only restart it when
        // the per-cooldown option explicitly allows it.
        if(
            m_states[i].active &&
            !configuration.restartWhileActive
            )
        {
            continue;
        }


        m_states[i].remainingMilliseconds =
            configuration.cooldown *
            1000;


        m_states[i].active =
            true;


        updateWidget(
            i
            );
    }
}


// ============================================================
// UPDATE COOLDOWNS
// ============================================================

void SpecialCooldownOverlay::updateCooldowns()
{
    if(!m_enabled)
    {
        return;
    }


    // ========================================================
    // TEMPO REALMENTE TRASCORSO
    //
    // Prima ogni tick scalava sempre 100 ms, ma un QTimer da 100 ms
    // non scatta mai esattamente ogni 100 ms (su Windows tende a
    // ritardare): il conteggio scorreva un po' piu' lento del
    // vero. Con il loop l'errore si accumulerebbe a ogni giro,
    // quindi si misura il tempo vero tra un tick e il successivo.
    // ========================================================

    qint64 elapsed = 100;

    if(m_tickClock.isValid())
    {
        elapsed = m_tickClock.restart();
    }
    else
    {
        m_tickClock.start();
    }


    for(
        int i = 0;
        i < m_states.size();
        ++i
        )
    {
        CooldownState &state =
            m_states[i];

        if(!state.active)
        {
            continue;
        }

        qint64 remaining =
            static_cast<qint64>(
                state.remainingMilliseconds
                )
            -
            elapsed;

        if(remaining <= 0)
        {
            const qint64 period =
                static_cast<qint64>(
                    state.configuration.cooldown
                    ) *
                1000;

            if(state.configuration.loop &&
                period > 0)
            {
                // ================================================
                // LOOP: arrivato a 0 RICOMINCIA da capo.
                //
                // Il tempo "in piu'" oltre lo zero (overshoot) non si
                // perde: il nuovo giro parte gia' consumato di quel
                // tanto, cosi' il periodo resta esatto. Se il tick e'
                // arrivato dopo piu' giri interi (GUI bloccata,
                // sospensione del PC) la fase si mantiene corretta.
                // ================================================

                const qint64 overshoot =
                    -remaining;

                remaining =
                    period -
                    (overshoot % period);
            }
            else
            {
                remaining = 0;

                state.active =
                    false;
            }
        }

        state.remainingMilliseconds =
            static_cast<int>(
                remaining
                );

        updateWidget(
            i
            );
    }
}


// ============================================================
// SAVE POSITION / SIZE
// ============================================================

void SpecialCooldownOverlay::savePositionsAndSizes()
{
    if(!m_manager)
    {
        return;
    }


    QList<SpecialCooldownConfiguration> configurations;


    for(
        int i = 0;
        i < m_states.size() &&
        i < m_widgets.size();
        ++i
        )
    {
        QWidget *widget =
            m_widgets[i];


        if(!widget)
        {
            continue;
        }


        m_states[i].configuration.position =
            widget->pos();


        m_states[i].configuration.size =
            widget->size();


        configurations.append(
            m_states[i].configuration
            );
    }


    m_manager->setConfigurations(
        configurations
        );


    m_manager->save();
}


// ============================================================
// KEY NAME
// ============================================================

QString SpecialCooldownOverlay::keyName(
    int key
    ) const
{
    if(
        key >= 'A' &&
        key <= 'Z'
        )
    {
        return QString(
            QChar(key)
            );
    }


    if(
        key >= '0' &&
        key <= '9'
        )
    {
        return QString(
            QChar(key)
            );
    }


    if(
        key >= 112 &&
        key <= 123
        )
    {
        return QString(
                   "F%1"
                   ).arg(
                key - 111
                );
    }


    switch(key)
    {
    case 162:
        return "Left Ctrl";

    case 163:
        return "Right Ctrl";

    case 160:
        return "Left Shift";

    case 161:
        return "Right Shift";

    case 164:
        return "Left Alt";

    case 165:
        return "Right Alt";

    case 91:
        return "Left Win";

    case 92:
        return "Right Win";

    case 32:
        return "Space";

    case 9:
        return "Tab";

    case 13:
        return "Enter";

    case 27:
        return "Esc";

    case 37:
        return "Left";

    case 38:
        return "Up";

    case 39:
        return "Right";

    case 40:
        return "Down";

    default:
        return QString(
                   "VK %1"
                   ).arg(key);
    }
}


void SpecialCooldownOverlay::setTransparency(
    int value
    )
{
    for(QWidget *widget : m_widgets)
    {
        SpecialCooldownWidget *specialWidget =
            static_cast<SpecialCooldownWidget *>(
                widget
                );

        specialWidget->setTransparency(
            value
            );
    }
}