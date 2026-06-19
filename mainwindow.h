#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QTextEdit>
#include <opencv2/opencv.hpp>
#include <vector>
#include <map>
#include <string>

// Čvor za Huffmanovo stablo (potrebno za simulaciju enkodera)
struct HuffmanNode {
    int val;
    int freq;
    HuffmanNode *left, *right;
    HuffmanNode(int v, int f) : val(v), freq(f), left(nullptr), right(nullptr) {}
    ~HuffmanNode() { delete left; delete right; }
};

// Komparator za priority_queue kod izgradnje Huffmanovog stabla
struct Compare {
    bool operator()(HuffmanNode* l, HuffmanNode* r) { return l->freq > r->freq; }
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void loadImage();
    void processImage();
    void resetImage();
    void saveImage();
    void onSliderValueChanged(int value);

private:
    // Tri prikaza za slike
    QGraphicsView *viewOriginal;
    QGraphicsView *viewFreq;
    QGraphicsView *viewProcessed;

    QGraphicsScene *sceneOriginal;
    QGraphicsScene *sceneFreq;
    QGraphicsScene *sceneProcessed;

    // Naslovi iznad slika
    QLabel *lblOriginalTitle;
    QLabel *lblFreqTitle;
    QLabel *lblProcessedTitle;

    // Kontrolni elementi
    QPushButton *btnLoad;
    QPushButton *btnReset;
    QPushButton *btnSave;
    QSlider *sliderQuality;
    QLabel *lblQuality;

    QTextEdit *txtReport;

    // Matrice za pohranu slika
    cv::Mat original;
    cv::Mat freqMatrixVisual;
    cv::Mat current;

    // Pomoćne funkcije interfejsa
    void showImages();
    QImage matToQImage(const cv::Mat &mat);

    // JPEG Algoritmi od nule
    void applyDCT8x8(const cv::Mat& src, cv::Mat& dst);
    void applyIDCT8x8(const cv::Mat& src, cv::Mat& dst);
    std::vector<int> zigzagScan(const cv::Mat& block);
    cv::Mat inverseZigzag(const std::vector<int>& stream);

    // Huffman algoritam
    void getHuffmanCodes(HuffmanNode* root, std::string str, std::map<int, std::string>& huffmanCode);
    long long simulateHuffmanEncoding(const std::vector<int>& stream);

    // Metrike evaluacije kvaliteta
    double calculatePSNR(const cv::Mat& I1, const cv::Mat& I2);
    double calculateSSIM(const cv::Mat& I1, const cv::Mat& I2);
    double calculateRMSE(const cv::Mat& I1, const cv::Mat& I2);
};

#endif // MAINWINDOW_H