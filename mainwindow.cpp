#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QWidget>
#include <QPixmap>
#include <QDebug>
#include <QElapsedTimer>
#include <QMessageBox>
#include <cmath>
#include <queue>

// Standardne JPEG matrice kvantizacije (prema JPEG ISO standardu)
const int Q50_LUMA[8][8] = {
    {16, 11, 10, 16, 24,  40,  51,  61},
    {12, 12, 14, 19, 26,  58,  60,  55},
    {14, 13, 16, 24, 40,  57,  69,  56},
    {14, 17, 22, 29, 51,  87,  80,  62},
    {18, 22, 37, 56, 68,  109, 103, 77},
    {24, 35, 55, 64, 81,  104, 113, 92},
    {49, 64, 78, 87, 103, 121, 120, 101},
    {72, 92, 95, 98, 112, 100, 103, 99}
};

const int Q50_CHROMA[8][8] = {
    {17, 18, 24, 47, 99, 99, 99, 99},
    {18, 21, 26, 66, 99, 99, 99, 99},
    {24, 26, 56, 99, 99, 99, 99, 99},
    {47, 66, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99}
};

// Zig-zag indeksna mapa za transformaciju 8x8 bloka u niz od 64 elementa
const int ZIGZAG_INDEX[64][2] = {
    {0,0}, {0,1}, {1,0}, {2,0}, {1,1}, {0,2}, {0,3}, {1,2},
    {2,1}, {3,0}, {4,0}, {3,1}, {2,2}, {1,3}, {0,4}, {0,5},
    {1,4}, {2,3}, {3,2}, {4,1}, {5,0}, {6,0}, {5,1}, {4,2},
    {3,3}, {2,4}, {1,5}, {0,6}, {0,7}, {1,6}, {2,5}, {3,4},
    {4,3}, {5,2}, {6,1}, {7,0}, {7,1}, {6,2}, {5,3}, {4,4},
    {3,5}, {2,6}, {1,7}, {2,7}, {3,6}, {4,5}, {5,4}, {6,3},
    {7,2}, {7,3}, {6,4}, {5,5}, {4,6}, {3,7}, {4,7}, {5,6},
    {6,5}, {7,4}, {7,5}, {6,6}, {5,7}, {6,7}, {7,6}, {7,7}
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // VAŽNO: Kreiramo centralni widget ručno kako bi zaobišli .ui fajl i fiksirali raspored sa 3 slike
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    // Inicijalizacija scena i grafičkih prikaza
    sceneOriginal = new QGraphicsScene(this);
    sceneFreq = new QGraphicsScene(this);
    sceneProcessed = new QGraphicsScene(this);

    viewOriginal = new QGraphicsView(this);
    viewOriginal->setScene(sceneOriginal);
    viewOriginal->setMinimumSize(320, 320);

    viewFreq = new QGraphicsView(this);
    viewFreq->setScene(sceneFreq);
    viewFreq->setMinimumSize(320, 320);

    viewProcessed = new QGraphicsView(this);
    viewProcessed->setScene(sceneProcessed);
    viewProcessed->setMinimumSize(320, 320);

    // Kreiranje tekstualnih naslova
    lblOriginalTitle = new QLabel("<b>1. Originalna Slika (Izvorni PNG)</b>", this);
    lblOriginalTitle->setAlignment(Qt::AlignCenter);

    lblFreqTitle = new QLabel("<b>2. Kvantizovani DCT Koeficijenti</b>", this);
    lblFreqTitle->setAlignment(Qt::AlignCenter);

    lblProcessedTitle = new QLabel("<b>3. Dekompresovana Slika (JPEG)</b>", this);
    lblProcessedTitle->setAlignment(Qt::AlignCenter);

    // Dugmad i kontrole
    btnLoad = new QPushButton("Učitaj Sliku");
    btnReset = new QPushButton("Resetuj");
    btnSave = new QPushButton("Spasi Sliku");

    lblQuality = new QLabel("Faktor Kvaliteta (Q): 50");
    sliderQuality = new QSlider(Qt::Horizontal);
    sliderQuality->setRange(1, 100);
    sliderQuality->setValue(50);

    txtReport = new QTextEdit();
    txtReport->setReadOnly(true);
    txtReport->setFixedWidth(310);

    // Izgradnja LAYOUT-a (Geometrije interfejsa)
    QHBoxLayout *mainHorizontalLayout = new QHBoxLayout(central);
    QVBoxLayout *leftVisualLayout = new QVBoxLayout();
    QVBoxLayout *rightControlLayout = new QVBoxLayout();

    // Tri kolone za tri slike
    QHBoxLayout *imagesLayout = new QHBoxLayout();

    QVBoxLayout *colOriginal = new QVBoxLayout();
    colOriginal->addWidget(lblOriginalTitle);
    colOriginal->addWidget(viewOriginal);

    QVBoxLayout *colFreq = new QVBoxLayout();
    colFreq->addWidget(lblFreqTitle);
    colFreq->addWidget(viewFreq);

    QVBoxLayout *colProcessed = new QVBoxLayout();
    colProcessed->addWidget(lblProcessedTitle);
    colProcessed->addWidget(viewProcessed);

    imagesLayout->addLayout(colOriginal);
    imagesLayout->addLayout(colFreq);
    imagesLayout->addLayout(colProcessed);

    leftVisualLayout->addLayout(imagesLayout);

    // Kontrole na dnu ekrana
    QHBoxLayout *bottomControls = new QHBoxLayout();
    bottomControls->addWidget(btnLoad);
    bottomControls->addWidget(btnReset);
    bottomControls->addWidget(btnSave);
    bottomControls->addWidget(lblQuality);
    bottomControls->addWidget(sliderQuality);
    leftVisualLayout->addLayout(bottomControls);

    QLabel *lblReportTitle = new QLabel("<b>CRITERIA EVALUATION REPORT</b>");
    lblReportTitle->setAlignment(Qt::AlignCenter);
    rightControlLayout->addWidget(lblReportTitle);
    rightControlLayout->addWidget(txtReport);

    mainHorizontalLayout->addLayout(leftVisualLayout, 4);
    mainHorizontalLayout->addLayout(rightControlLayout, 1);

    // Povezivanje akcija
    connect(btnLoad, &QPushButton::clicked, this, &MainWindow::loadImage);
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::resetImage);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::saveImage);
    connect(sliderQuality, &QSlider::valueChanged, this, &MainWindow::onSliderValueChanged);

    // Postavljanje prostranih inicijalnih dimenzija aplikacije
    setMinimumSize(1300, 700);
    resize(1500, 760);
}

MainWindow::~MainWindow() {}

void MainWindow::loadImage() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open Image", "", "Images (*.png *.jpg *.jpeg *.bmp)");
    if (fileName.isEmpty()) return;

    original = cv::imread(fileName.toStdString(), cv::IMREAD_COLOR);
    if (original.empty()) return;

    // Rezanje slike na dimenzije djeljive sa 8 radi ispravnog 8x8 DCT bloka
    int rows = (original.rows / 8) * 8;
    int cols = (original.cols / 8) * 8;
    original = original(cv::Rect(0, 0, cols, rows)).clone();

    current = original.clone();
    freqMatrixVisual = cv::Mat::zeros(rows, cols, CV_8UC3);
    txtReport->clear();
    showImages();
    processImage();
}

void MainWindow::onSliderValueChanged(int value) {
    lblQuality->setText(QString("Faktor Kvaliteta (Q): %1").arg(value));
    processImage();
}

void MainWindow::getHuffmanCodes(HuffmanNode* root, std::string str, std::map<int, std::string>& huffmanCode) {
    if (root == nullptr) return;
    if (!root->left && !root->right) {
        huffmanCode[root->val] = str;
    }
    getHuffmanCodes(root->left, str + "0", huffmanCode);
    getHuffmanCodes(root->right, str + "1", huffmanCode);
}

long long MainWindow::simulateHuffmanEncoding(const std::vector<int>& stream) {
    if(stream.empty()) return 0;

    std::map<int, int> freq;
    for (int x : stream) {
        freq[x]++;
    }

    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, Compare> pq;
    for (auto pair : freq) {
        pq.push(new HuffmanNode(pair.first, pair.second));
    }

    if(pq.empty()) return 0;

    while (pq.size() != 1) {
        HuffmanNode *left = pq.top(); pq.pop();
        HuffmanNode *right = pq.top(); pq.pop();
        int sum = left->freq + right->freq;
        HuffmanNode *parent = new HuffmanNode(0, sum);
        parent->left = left;
        parent->right = right;
        pq.push(parent);
    }

    HuffmanNode* root = pq.top();
    std::map<int, std::string> huffmanCode;
    getHuffmanCodes(root, "", huffmanCode);

    long long totalBits = 0;
    for (int x : stream) {
        totalBits += huffmanCode[x].length();
    }

    delete root;
    return totalBits;
}

void MainWindow::processImage() {
    if (original.empty()) return;

    int rows = original.rows;
    int cols = original.cols;

    QElapsedTimer timer;
    timer.start();

    cv::Mat ycbcrImg;
    cv::cvtColor(original, ycbcrImg, cv::COLOR_BGR2YCrCb);

    std::vector<cv::Mat> channels(3);
    cv::split(ycbcrImg, channels);

    std::vector<cv::Mat> decompressedChannels(3);
    decompressedChannels[0] = cv::Mat::zeros(rows, cols, CV_8UC1);
    decompressedChannels[1] = cv::Mat::zeros(rows, cols, CV_8UC1);
    decompressedChannels[2] = cv::Mat::zeros(rows, cols, CV_8UC1);

    freqMatrixVisual = cv::Mat::zeros(rows, cols, CV_8UC3);

    int quality = sliderQuality->value();
    double scale = (quality < 50) ? (50.0 / quality) : (2.0 - (quality * 2.0 / 100.0));
    if (scale == 0) scale = 0.01;

    std::vector<int> globalCoefficientStream;
    globalCoefficientStream.reserve(rows * cols * 3);

    for (int ch = 0; ch < 3; ++ch) {
        const int (*currentQMatrix)[8] = (ch == 0) ? Q50_LUMA : Q50_CHROMA;

        for (int r = 0; r < rows; r += 8) {
            for (int c = 0; c < cols; c += 8) {

                cv::Mat block = cv::Mat(8, 8, CV_32FC1);
                for (int i = 0; i < 8; ++i) {
                    for (int j = 0; j < 8; ++j) {
                        block.at<float>(i, j) = static_cast<float>(channels[ch].at<uchar>(r + i, c + j)) - 128.0f;
                    }
                }

                cv::Mat dctBlock = cv::Mat::zeros(8, 8, CV_32FC1);
                applyDCT8x8(block, dctBlock);

                cv::Mat quantBlock = cv::Mat::zeros(8, 8, CV_32FC1);
                for (int i = 0; i < 8; ++i) {
                    for (int j = 0; j < 8; ++j) {
                        float qValue = std::round(currentQMatrix[i][j] * scale);
                        float qCoeff = std::round(dctBlock.at<float>(i, j) / qValue);
                        quantBlock.at<float>(i, j) = qCoeff;

                        // Vizuelizacija frekvencija (skaliranje intenziteta radi bolje uočljivosti)
                        float visualVal = std::abs(qCoeff) * 8.0f;
                        freqMatrixVisual.at<cv::Vec3b>(r + i, c + j)[ch] = static_cast<uchar>(std::min(255.0f, visualVal));
                    }
                }

                std::vector<int> stream = zigzagScan(quantBlock);
                for (int coef : stream) {
                    globalCoefficientStream.push_back(coef);
                }

                cv::Mat invQuantBlock = inverseZigzag(stream);
                cv::Mat invDctBlock = cv::Mat::zeros(8, 8, CV_32FC1);
                for (int i = 0; i < 8; ++i) {
                    for (int j = 0; j < 8; ++j) {
                        float qValue = std::round(currentQMatrix[i][j] * scale);
                        invDctBlock.at<float>(i, j) = invQuantBlock.at<float>(i, j) * qValue;
                    }
                }

                cv::Mat reconBlock = cv::Mat::zeros(8, 8, CV_32FC1);
                applyIDCT8x8(invDctBlock, reconBlock);

                for (int i = 0; i < 8; ++i) {
                    for (int j = 0; j < 8; ++j) {
                        float pixelVal = reconBlock.at<float>(i, j) + 128.0f;
                        pixelVal = std::max(0.0f, std::min(255.0f, pixelVal));
                        decompressedChannels[ch].at<uchar>(r + i, c + j) = static_cast<uchar>(pixelVal);
                    }
                }
            }
        }
    }

    cv::Mat decompressedYCrCb;
    cv::merge(decompressedChannels, decompressedYCrCb);
    cv::Mat finalColorImg;
    cv::cvtColor(decompressedYCrCb, finalColorImg, cv::COLOR_YCrCb2BGR);

    // Izračunavanje Huffmanovih rezultata
    long long totalHuffmanBits = simulateHuffmanEncoding(globalCoefficientStream);
    double actualBpp = (double)totalHuffmanBits / (rows * cols);
    double compressionRatio = 24.0 / actualBpp;

    qint64 elapsedTimeMs = timer.elapsed();

    double psnr = calculatePSNR(original, finalColorImg);
    double ssim = calculateSSIM(original, finalColorImg);
    double rmse = calculateRMSE(original, finalColorImg);

    QString report = QString(
                         "<body style='font-family: sans-serif; color: #222;'>"
                         "<h3 style='color: #0055aa; margin-bottom: 2px;'>Analiza za Q = %1</h3>"
                         "<p style='font-size: 11px; color: #666; margin-top: 0;'>Rezolucija: %2 x %3</p>"
                         "<hr style='border: 0; border-top: 1px solid #ccc;'>"
                         "<h4 style='margin-bottom: 5px;'>1. Metrike Kvaliteta</h4>"
                         "• PSNR: <font color='#228b22'><b>%4 dB</b></font><br>"
                         "• RMSE: <b>%5 nijanse</b><br>"
                         "• SSIM: <font color='#0000ff'><b>%6</b></font>"
                         "<h4 style='margin-bottom: 5px;'>2. Huffman Rezultati</h4>"
                         "• Veličina: <b>%7 b</b><br>"
                         "• Gustoća (bpp): <b>%8 bpp</b><br>"
                         "• Omjer (CR): <font color='#b22222'><b>%9 : 1</b></font>"
                         "<h4 style='margin-bottom: 5px;'>3. Kompleksnost</h4>"
                         "• Vrijeme obrade: <b>%10 ms</b>"
                         "</body>"
                         )
                         .arg(quality).arg(cols).arg(rows)
                         .arg(psnr, 0, 'f', 2).arg(rmse, 0, 'f', 2).arg(ssim, 0, 'f', 4)
                         .arg(totalHuffmanBits).arg(actualBpp, 0, 'f', 2).arg(compressionRatio, 0, 'f', 1)
                         .arg(elapsedTimeMs);

    txtReport->setHtml(report);
    current = finalColorImg;
    showImages();
}

void MainWindow::saveImage() {
    if (current.empty()) {
        QMessageBox::warning(this, "Greška", "Nema procesirane slike za spasavanje!");
        return;
    }
    QString savePath = QFileDialog::getSaveFileName(this, "Spasi Rekonstruisanu Sliku", "", "JPEG (*.jpg);;PNG (*.png);;BMP (*.bmp)");
    if (!savePath.isEmpty()) {
        cv::imwrite(savePath.toStdString(), current);
        QMessageBox::information(this, "Uspjeh", "Slika je uspješno spašena na:\n" + savePath);
    }
}

void MainWindow::showImages() {
    sceneOriginal->clear();
    sceneFreq->clear();
    sceneProcessed->clear();
    if (original.empty()) return;

    // 1. Originalna slika
    QImage qImgOrig = matToQImage(original);
    sceneOriginal->addPixmap(QPixmap::fromImage(qImgOrig));
    viewOriginal->setSceneRect(qImgOrig.rect());
    viewOriginal->fitInView(sceneOriginal->sceneRect(), Qt::KeepAspectRatio);

    // 2. Vizuelizacija frekvencija (Srednji ekran)
    QImage qImgFreq = matToQImage(freqMatrixVisual);
    sceneFreq->addPixmap(QPixmap::fromImage(qImgFreq));
    viewFreq->setSceneRect(qImgFreq.rect());
    viewFreq->fitInView(sceneFreq->sceneRect(), Qt::KeepAspectRatio);

    // 3. Rekonstruisana slika nakon IDCT-a
    QImage qImgProc = matToQImage(current);
    sceneProcessed->addPixmap(QPixmap::fromImage(qImgProc));
    viewProcessed->setSceneRect(qImgProc.rect());
    viewProcessed->fitInView(sceneProcessed->sceneRect(), Qt::KeepAspectRatio);
}

void MainWindow::applyDCT8x8(const cv::Mat& src, cv::Mat& dst) {
    const double pi = std::acos(-1.0);
    for (int u = 0; u < 8; ++u) {
        for (int v = 0; v < 8; ++v) {
            double sum = 0.0;
            for (int x = 0; x < 8; ++x) {
                for (int y = 0; y < 8; ++y) {
                    sum += src.at<float>(x, y) * std::cos(((2 * x + 1) * u * pi) / 16.0) * std::cos(((2 * y + 1) * v * pi) / 16.0);
                }
            }
            double cu = (u == 0) ? (1.0 / std::sqrt(2.0)) : 1.0;
            double cv = (v == 0) ? (1.0 / std::sqrt(2.0)) : 1.0;
            dst.at<float>(u, v) = static_cast<float>(0.25 * cu * cv * sum);
        }
    }
}

void MainWindow::applyIDCT8x8(const cv::Mat& src, cv::Mat& dst) {
    const double pi = std::acos(-1.0);
    for (int x = 0; x < 8; ++x) {
        for (int y = 0; y < 8; ++y) {
            double sum = 0.0;
            for (int u = 0; u < 8; ++u) {
                for (int v = 0; v < 8; ++v) {
                    double cu = (u == 0) ? (1.0 / std::sqrt(2.0)) : 1.0;
                    double cv = (v == 0) ? (1.0 / std::sqrt(2.0)) : 1.0;
                    sum += cu * cv * src.at<float>(u, v) * std::cos(((2 * x + 1) * u * pi) / 16.0) * std::cos(((2 * y + 1) * v * pi) / 16.0);
                }
            }
            dst.at<float>(x, y) = static_cast<float>(0.25 * sum);
        }
    }
}

std::vector<int> MainWindow::zigzagScan(const cv::Mat& block) {
    std::vector<int> stream(64);
    for (int i = 0; i < 64; ++i) {
        int r = ZIGZAG_INDEX[i][0];
        int c = ZIGZAG_INDEX[i][1];
        stream[i] = static_cast<int>(block.at<float>(r, c));
    }
    return stream;
}

cv::Mat MainWindow::inverseZigzag(const std::vector<int>& stream) {
    cv::Mat block = cv::Mat::zeros(8, 8, CV_32FC1);
    for (int i = 0; i < 64; ++i) {
        int r = ZIGZAG_INDEX[i][0];
        int c = ZIGZAG_INDEX[i][1];
        block.at<float>(r, c) = static_cast<float>(stream[i]);
    }
    return block;
}

double MainWindow::calculatePSNR(const cv::Mat& I1, const cv::Mat& I2) {
    cv::Mat s1;
    cv::absdiff(I1, I2, s1);
    s1.convertTo(s1, CV_32F);
    s1 = s1.mul(s1);
    cv::Scalar s = sum(s1);
    double sse = s.val[0] + s.val[1] + s.val[2];
    if (sse <= 1e-10) return 0;
    double mse = sse / (double)(I1.channels() * I1.total());
    return 10.0 * std::log10((255 * 255) / mse);
}

double MainWindow::calculateRMSE(const cv::Mat& I1, const cv::Mat& I2) {
    cv::Mat s1;
    cv::absdiff(I1, I2, s1);
    s1.convertTo(s1, CV_32F);
    s1 = s1.mul(s1);
    cv::Scalar s = sum(s1);
    double sse = s.val[0] + s.val[1] + s.val[2];
    double mse = sse / (double)(I1.channels() * I1.total());
    return std::sqrt(mse);
}

double MainWindow::calculateSSIM(const cv::Mat& I1, const cv::Mat& I2) {
    const double C1 = 6.5025, C2 = 58.5225;
    cv::Mat I1_f, I2_f;
    I1.convertTo(I1_f, CV_32F);
    I2.convertTo(I2_f, CV_32F);
    cv::Mat I1_2 = I1_f.mul(I1_f);
    cv::Mat I2_2 = I2_f.mul(I2_f);
    cv::Mat I1_I2 = I1_f.mul(I2_f);
    cv::Mat mu1, mu2;
    cv::GaussianBlur(I1_f, mu1, cv::Size(11, 11), 1.5);
    cv::GaussianBlur(I2_f, mu2, cv::Size(11, 11), 1.5);
    cv::Mat mu1_2 = mu1.mul(mu1);
    cv::Mat mu2_2 = mu2.mul(mu2);
    cv::Mat mu1_mu2 = mu1.mul(mu2);
    cv::Mat sigma1_2, sigma2_2, sigma12;
    cv::GaussianBlur(I1_2, sigma1_2, cv::Size(11, 11), 1.5);
    sigma1_2 -= mu1_2;
    cv::GaussianBlur(I2_2, sigma2_2, cv::Size(11, 11), 1.5);
    sigma2_2 -= mu2_2;
    cv::GaussianBlur(I1_I2, sigma12, cv::Size(11, 11), 1.5);
    sigma12 -= mu1_mu2;
    cv::Mat t1 = 2 * mu1_mu2 + C1;
    cv::Mat t2 = 2 * sigma12 + C2;
    cv::Mat t3 = t1.mul(t2);
    cv::Mat b1 = mu1_2 + mu2_2 + C1;
    cv::Mat b2 = sigma1_2 + sigma2_2 + C2;
    cv::Mat b3 = b1.mul(b2);
    cv::Mat ssim_map;
    cv::divide(t3, b3, ssim_map);
    cv::Scalar m = mean(ssim_map);
    return (m.val[0] + m.val[1] + m.val[2]) / 3.0;
}

void MainWindow::resetImage() {
    if (original.empty()) return;
    current = original.clone();
    sliderQuality->setValue(50);
    txtReport->clear();
    showImages();
}

QImage MainWindow::matToQImage(const cv::Mat &mat) {
    if (mat.empty()) return QImage();
    if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        return QImage(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
    } else if (mat.type() == CV_8UC1) {
        return QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8).copy();
    }
    return QImage();
}