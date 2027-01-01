#include "Menu/ScrollableMenu.hpp"

#include "esp_log.h"
#define TAG "ScrollableMenu"

ScrollableMenu::ScrollableMenu(int height) :
    m_scrollPosition(0), m_height(height), m_offset(0) {

}

void ScrollableMenu::draw(u8g2_t *u8g2, int y) {
    if (m_offset > 0 && m_scrollPosition > 0) {
        Menu::drawFrom(u8g2, y + m_offset - m_subViews[m_scrollPosition - 1]->getHeight(), m_scrollPosition - 1);
    } else {
        Menu::drawFrom(u8g2, y + m_offset, m_scrollPosition);
    }

    u8g2_SetDrawColor(u8g2, 0);
    u8g2_DrawBox(u8g2, 0, 0, u8g2_GetDisplayWidth(u8g2), y);
    u8g2_DrawBox(u8g2, 0, y + m_height, u8g2_GetDisplayWidth(u8g2), u8g2_GetDisplayHeight(u8g2));
    u8g2_DrawBox(u8g2, u8g2_GetDisplayWidth(u8g2) - 2, y, 2, m_height);

    int start = 0;
    for (size_t i = 0; i < m_scrollPosition; i++)
        start += m_subViews[i]->getHeight();
    int end = start;
    for (size_t i = m_scrollPosition; i < m_subViews.size(); i++)
        end += m_subViews[i]->getHeight();

    end = end < 1 ? 1 : end;

    int barOffset = (start - m_offset) * (m_height - 4) / end;
    int barHeight = m_height * (m_height - 4) / end;

    barHeight = barHeight < 1 ? 1 : barHeight > m_height - 4 ? m_height - 4 : barHeight;

    u8g2_SetDrawColor(u8g2, 1);
    u8g2_DrawBox(u8g2, u8g2_GetDisplayWidth(u8g2) - 2, y, 2, 1);
    u8g2_DrawBox(u8g2, u8g2_GetDisplayWidth(u8g2) - 2, y + m_height - 1, 2, 1);
    u8g2_DrawBox(u8g2, u8g2_GetDisplayWidth(u8g2) - 2, y + 2 + barOffset, 2, barHeight);
}

int ScrollableMenu::getDrawPriority(void) {
    return 2;
}

int ScrollableMenu::getHeight(void) {
    return m_height;
}

int ScrollableMenu::wheel(int count) {
    count = Menu::wheel(count);

    if (m_subViews.empty() || m_current >= m_subViews.size()) {
        m_scrollPosition = 0;
        m_offset = 0;
        return count;
    }

    // Scroll in pixels so that sub views taller than a row (such as full-height
    // pages) stay aligned to the top of the view.
    int contentHeight = 0;
    int selectedTop = 0;
    int selectedBottom = 0;
    for (size_t i = 0; i < m_subViews.size(); i++) {
        int itemHeight = m_subViews[i]->getHeight();
        if (i == m_current) {
            selectedTop = contentHeight;
            selectedBottom = contentHeight + itemHeight;
        }
        contentHeight += itemHeight;
    }

    int scrollTop = 0;
    for (size_t i = 0; i < m_scrollPosition && i < m_subViews.size(); i++) {
        scrollTop += m_subViews[i]->getHeight();
    }
    scrollTop -= m_offset;

    // Selection frames are drawn 1 px taller than getHeight(): keep that pixel
    // visible, but never scroll the top of the selected view out of sight.
    if (selectedBottom + 1 > scrollTop + m_height) {
        scrollTop = selectedBottom + 1 - m_height;
        if (scrollTop > selectedTop) scrollTop = selectedTop;
    } else if (selectedTop < scrollTop) {
        scrollTop = selectedTop;
    }

    int maxScrollTop = contentHeight + 1 > m_height ? contentHeight + 1 - m_height : 0;
    if (scrollTop > maxScrollTop) scrollTop = maxScrollTop;
    if (scrollTop < 0) scrollTop = 0;

    // Store as the first visible view and its (non-positive) offset.
    int start = 0;
    m_scrollPosition = 0;
    m_offset = 0;
    for (size_t i = 0; i < m_subViews.size(); i++) {
        int itemHeight = m_subViews[i]->getHeight();
        if (start + itemHeight > scrollTop) {
            m_scrollPosition = i;
            m_offset = start - scrollTop;
            break;
        }
        start += itemHeight;
    }

    return count;
}

int ScrollableMenu::getContentHeight(void) {
    return Menu::getHeight();
}

void ScrollableMenu::resetCurrentView(void) {
    Menu::resetCurrentView();
    m_scrollPosition = 0;
    m_offset = 0;
    wheel(0);
}