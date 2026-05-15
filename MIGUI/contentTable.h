//
// Created by nikolaj on 3/1/26.
//

#ifndef MIGUIDEMO_CONTENTTABLE_H
#define MIGUIDEMO_CONTENTTABLE_H
#include <set>
#include <vector>

#include "control.h"


class contentTable : public control {
public:
    explicit contentTable(const std::vector<std::shared_ptr<control>>& header, const std::vector<std::vector<std::shared_ptr<control>>>& rows, int spacing, Uint8 headerR=100, Uint8 headerG=100, Uint8 headerB=100, Uint8 scrollR=200, Uint8 scrollG=200, Uint8 scrollB=200, Uint8 selectedR=100, Uint8 selectedG=100, Uint8 selectedB=200);
    ~contentTable() override;

    ///Render the control
    void render(SDL_Renderer* renderer, int screenWidth, int screenHeight, int depth, SDL_Rect& clip) override;
    ///Update the control
    void update(const inputData& userInputs, int screenWidth, int screenHeight, bool covered, SDL_Rect& clip) override;

    void setX0(int x0) override;
    void setY0(int y0) override;

    void setDepth(int depth) override;
    [[nodiscard]] int getMaxDepth() const override;

    [[nodiscard]] const std::set<size_t>& getSelectedRows() const {return selectedRows;}

    [[nodiscard]] bool getIsRightClicked() const {return isRightClicked;}

    void setAvailableWidth(int width) override {
        availableWidth = width;
        width_ = std::min(localColumnPosition_.back(),availableWidth);
        updateChildPosition();

    }
    void setAvailableHeight(int height) override {
        availableHeight = height;
        height_=std::min(localRowPosition_.back(),availableHeight);
        updateChildPosition();
    }
private:

    void recalcCols();
    void recalcRows();

    void updateChildPosition();


    Uint8 headerR_, headerG_, headerB_;
    Uint8 selectedR_, selectedG_, selectedB_;
    Uint8 scrollR_, scrollG_, scrollB_;

    int spacing_;
    std::vector<std::shared_ptr<control>> header_;
    std::vector<std::vector<std::shared_ptr<control>>> rows_;

    ///Used for aligning the header and the rows
    std::vector <int> localRowPosition_, localColumnPosition_;

    std::set<size_t> selectedRows;
    //Did the user right click inside the table
    bool isRightClicked;

    int availableWidth, availableHeight;

    double horizontalScrollFactor;
    double verticalScrollFactor;

    int scrollBarHandleSize;

    bool scrollingHorizontal;
    bool scrollingVertical;
};


#endif //MIGUIDEMO_CONTENTTABLE_H