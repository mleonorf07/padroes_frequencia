#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    // 1. Carregar a imagem
    cv::Mat img = cv::imread("imagem.jpg");
    
    if (img.empty()) {
        std::cout << "Erro: Nao foi possivel carregar a imagem!" << std::endl;
        return -1;
    }

    // 2. Parâmetros das scanlines
    int periodicity = 3;   // De quantas em quantas linhas aparece a risca escura
    double darkeningFactor = 0.6; // Intensidade do escurecimento (0.0 = preto total, 1.0 = sem alteração)

    // 3. Percorrer a imagem linha a linha
    for (int y = 0; y < img.rows; y++) {
        // Se a linha atual for múltipla da periodicidade, aplicamos o efeito de scanline
        if (y % periodicity == 0) {
            for (int x = 0; x < img.cols; x++) {
                // Obter referência ao píxel (BGR)
                cv::Vec3b& pixel = img.at<cv::Vec3b>(y, x);

                // Multiplicar cada canal de cor por um fator menor que 1 para escurecer o píxel
                pixel[0] = static_cast<uchar>(pixel[0] * darkeningFactor); // Azul
                pixel[1] = static_cast<uchar>(pixel[1] * darkeningFactor); // Verde
                pixel[2] = static_cast<uchar>(pixel[2] * darkeningFactor); // Vermelho
            }
        }
    }

    // 4. Mostrar o resultado e guardar
    cv::imshow("Scanlines - Ponto 2", img);
    cv::imwrite("resultado_ponto2.jpg", img);
    
    std::cout << "Efeito de scanlines aplicado com sucesso! Pressiona qualquer tecla para fechar." << std::endl;
    cv::waitKey(0);

    return 0;
}
