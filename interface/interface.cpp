#include "interface.h"
#include "../selecao/selecao.h"
#include "../calculo/calculo.h"
#include "../cena/cena.h"

#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QAction>
#include <QLabel>
#include <QScrollArea>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <QInputDialog>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QScreen>
#include <QStyleHints>

#include <vector>
#include <algorithm>

// ---------------------------------------------------------------------------
// Estado do programa (antes eram as variáveis globais do main.cpp)
// ---------------------------------------------------------------------------
double lado_maximo = 900;
ponto pf1, pf2;
ponto v;
ponto QueroMedirChao, QueroMedirBase, QueroMedirTopo;
ponto AlturaConhecidaChao, AlturaConhecidaBase, AlturaConhecidaTopo;
double alturaConhecida;

bool temPf1 = false, temPf2 = false, temV = false, temReferencia = false;
bool temAlturaCamera = false;     // vira true depois do primeiro calculaAltura

// Uma medição feita: os pontos clicados e a altura que deu
struct Medicao {
    ponto chao, base, topo;
    double altura;
};
std::vector<Medicao> medicoes;

// Para poder refazer: a foto sem nenhum desenho e os cliques de cada etapa.
// A tela é sempre redesenhada a partir disso, então refazer uma etapa
// apaga o desenho antigo dela.
cv::Mat imagemOriginal;
std::vector<ponto> cliquesPf1, cliquesPf2, cliquesV;
std::vector<ponto> cliquesOperacao;   // cliques da operação em andamento
bool ocupado = false;                 // true enquanto uma operação espera cliques


// ---------------------------------------------------------------------------
// Área que mostra a foto. Ela tem exatamente o tamanho da imagem,
// então a posição do clique já é a coordenada do pixel.
// ---------------------------------------------------------------------------
class TelaImagem : public QWidget {
public:
    // Copia a cv::Mat "imagem" (BGR) para uma QImage e redesenha
    void atualiza() {
        if (imagem.empty())
            return;
        qimg = QImage(imagem.data, imagem.cols, imagem.rows, (int)imagem.step,
                      QImage::Format_BGR888).copy();
        setFixedSize(qimg.size());
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter pintor(this);
        pintor.drawImage(0, 0, qimg);
    }

    // Faz o papel do setMouseCallback: repassa o clique esquerdo para o selecao
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() != Qt::LeftButton)
            return;
        QPoint pos = e->position().toPoint();
        recebeClique(pos.x(), pos.y());
        if (ocupado)   // guarda o clique para conseguir redesenhar depois
            cliquesOperacao.push_back(ponto{ (double)pos.x(), (double)pos.y() });
    }

private:
    QImage qimg;
};

TelaImagem* tela = nullptr;

// Declaradas no selecao.h, feitas aqui porque dependem do Qt
void mostraImagem() {
    if (tela)
        tela->atualiza();
}

void esperaEvento() {
    // Processa os eventos da janela (cliques, desenho...) e, se não houver nenhum,
    // dorme até chegar o próximo. Faz o papel do waitKey(10) antigo.
    QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents);
}


// ---------------------------------------------------------------------------
// Desenhos sobre a foto
// ---------------------------------------------------------------------------
cv::Point paraCv(ponto p) {
    return cv::Point((int)p.x, (int)p.y);
}

// desenha o horizonte esticado bem além dos dois pontos de fuga
void desenhaHorizonte(){
    double dx = pf2.x - pf1.x, dy = pf2.y - pf1.y;
    cv::line(imagem, cv::Point(pf1.x - 10*dx, pf1.y - 10*dy),
                     cv::Point(pf1.x + 10*dx, pf1.y + 10*dy), cv::Scalar(0, 165, 255), 2);
}

// segmento base-topo com a altura escrita do lado do topo
void desenhaAltura(ponto base, ponto topo, double altura, cv::Scalar cor) {
    cv::line(imagem, paraCv(base), paraCv(topo), cor, 2);
    char texto[32];
    snprintf(texto, sizeof(texto), "%.2f m", altura);
    cv::Point pos = paraCv(topo) + cv::Point(8, -8);
    cv::putText(imagem, texto, pos, cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 0), 4);
    cv::putText(imagem, texto, pos, cv::FONT_HERSHEY_SIMPLEX, 0.6, cor, 2);
}

// as duas bordas clicadas de um ponto de fuga (cliques 0-1 e 2-3)
void desenhaBordas(const std::vector<ponto>& cliques, cv::Scalar cor) {
    for (size_t i = 0; i + 1 < cliques.size(); i += 2)
        cv::line(imagem, paraCv(cliques[i]), paraCv(cliques[i + 1]), cor, 2);
    for (const ponto& p : cliques)
        cv::circle(imagem, paraCv(p), 4, cor, -1);
}

// Volta para a foto limpa e desenha só o que está definido agora
void redesenhaTudo() {
    if (imagemOriginal.empty())
        return;
    imagem = imagemOriginal.clone();
    if (temPf1) desenhaBordas(cliquesPf1, cv::Scalar(0, 0, 255));      // vermelho
    if (temPf2) desenhaBordas(cliquesPf2, cv::Scalar(255, 0, 255));    // rosa
    if (temV)   desenhaBordas(cliquesV,   cv::Scalar(255, 255, 0));    // ciano
    if (temPf1 && temPf2)
        desenhaHorizonte();
    if (temReferencia)
        desenhaAltura(AlturaConhecidaBase, AlturaConhecidaTopo, alturaConhecida, cv::Scalar(0, 200, 0));
    for (const Medicao& m : medicoes)
        desenhaAltura(m.base, m.topo, m.altura, cv::Scalar(255, 120, 0));
    mostraImagem();
}


// ---------------------------------------------------------------------------
// Janela principal
// ---------------------------------------------------------------------------
class Janela : public QMainWindow {
public:
    Janela() {
        setWindowTitle("Single View Metrology");

        // --- barra de botões em cima ---
        QToolBar* barra = addToolBar("Ações");
        barra->setMovable(false);
        barra->setToolButtonStyle(Qt::ToolButtonTextOnly);

        botaoAbrir = barra->addAction("Abrir imagem");
        barra->addSeparator();
        botaoPf1 = barra->addAction("Ponto de fuga 1");
        botaoPf2 = barra->addAction("Ponto de fuga 2");
        botaoV   = barra->addAction("Ponto de fuga vertical");
        barra->addSeparator();
        botaoRef   = barra->addAction("Referência");
        botaoMedir = barra->addAction("Medir");
        barra->addSeparator();
        botaoDesfazer = barra->addAction("Apagar última medição");
        botaoLimpar   = barra->addAction("Limpar tudo");

        connect(botaoAbrir, &QAction::triggered, this, [this]{ abrirImagem(); });
        connect(botaoPf1,   &QAction::triggered, this, [this]{ definePontoDeFuga(pf1, temPf1, cliquesPf1, "Ponto de fuga 1",
            "Clique 2 pontos numa borda do chão e depois 2 pontos numa borda paralela a ela."); });
        connect(botaoPf2,   &QAction::triggered, this, [this]{ definePontoDeFuga(pf2, temPf2, cliquesPf2, "Ponto de fuga 2",
            "Clique 2 bordas do chão na outra direção (2 pontos em cada)."); });
        connect(botaoV,     &QAction::triggered, this, [this]{ definePontoDeFuga(v, temV, cliquesV, "Ponto de fuga vertical",
            "Clique 2 bordas verticais (2 pontos em cada)."); });
        connect(botaoRef,   &QAction::triggered, this, [this]{ defineReferencia(); });
        connect(botaoMedir, &QAction::triggered, this, [this]{ medir(); });
        connect(botaoDesfazer, &QAction::triggered, this, [this]{ apagaUltimaMedicao(); });
        connect(botaoLimpar,   &QAction::triggered, this, [this]{ limpaTudo(); });

        // --- coluna de valores à esquerda ---
        QWidget* painel = new QWidget;
        painel->setFixedWidth(260);
        QVBoxLayout* colunaLayout = new QVBoxLayout(painel);

        instrucao = new QLabel;
        instrucao->setWordWrap(true);
        instrucao->setStyleSheet("background:#fff8d6; color:#000; border:1px solid #e0c860; padding:6px;");

        valores = new QLabel;
        valores->setWordWrap(true);
        valores->setTextFormat(Qt::RichText);
        valores->setAlignment(Qt::AlignTop | Qt::AlignLeft);

        colunaLayout->addWidget(instrucao);
        colunaLayout->addWidget(valores);
        colunaLayout->addStretch();

        // --- foto à direita (com barra de rolagem se não couber) ---
        tela = new TelaImagem;
        QScrollArea* rolagem = new QScrollArea;
        rolagem->setWidget(tela);
        rolagem->setAlignment(Qt::AlignCenter);

        QWidget* centro = new QWidget;
        QHBoxLayout* layout = new QHBoxLayout(centro);
        layout->addWidget(painel);
        layout->addWidget(rolagem, 1);
        setCentralWidget(centro);

        mostraInstrucao("Abra uma imagem para começar.");
        atualizaBotoes();
        atualizaPainel();
    }

protected:
    // Esc desiste da operação em andamento
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Escape && ocupado)
            cancelarCliques = true;
        else
            QMainWindow::keyPressEvent(e);
    }

    // Fechar a janela no meio de uma operação: tira o pegaPonto da espera
    void closeEvent(QCloseEvent* e) override {
        cancelarCliques = true;
        e->accept();
    }

private:
    QAction *botaoAbrir, *botaoPf1, *botaoPf2, *botaoV, *botaoRef, *botaoMedir;
    QAction *botaoDesfazer, *botaoLimpar;
    QLabel* instrucao;
    QLabel* valores;

    // ----- controle das operações -----
    void comecaOperacao() {
        ocupado = true;
        cancelarCliques = false;
        cliquesOperacao.clear();
        atualizaBotoes();
    }

    void terminaOperacao() {
        ocupado = false;
        redesenhaTudo();   // tira as bolinhas de tentativas canceladas e os desenhos refeitos
        atualizaBotoes();
        atualizaPainel();
        mostraInstrucao("Escolha uma ação na barra de cima.<br><br>"
                        "Errou alguma etapa? Clique no botão dela de novo para refazer.");
    }

    void atualizaBotoes() {
        bool temImagem = !imagem.empty();
        botaoAbrir->setEnabled(!ocupado);
        botaoPf1->setEnabled(!ocupado && temImagem);
        botaoPf2->setEnabled(!ocupado && temImagem);
        botaoV->setEnabled(!ocupado && temImagem);
        botaoRef->setEnabled(!ocupado && temImagem);
        botaoMedir->setEnabled(!ocupado && temImagem);
        botaoDesfazer->setEnabled(!ocupado && !medicoes.empty());
        botaoLimpar->setEnabled(!ocupado && temImagem);
    }

    // Refazer um ponto de fuga ou a referência muda a conta:
    // as medições antigas foram feitas com os valores antigos
    void descartaMedicoes() {
        medicoes.clear();
        temAlturaCamera = false;
    }

    void mostraInstrucao(const QString& texto) {
        instrucao->setText(texto);
    }

    // ----- coluna da esquerda -----
    QString textoPonto(ponto p, bool tem) {
        if (!tem)
            return "<span style='color:gray'>não definido</span>";
        return QString("(%1, %2)").arg(p.x, 0, 'f', 1).arg(p.y, 0, 'f', 1);
    }

    void atualizaPainel() {
        QString t;
        t += "<b>Ponto de fuga 1</b><br>" + textoPonto(pf1, temPf1) + "<br><br>";
        t += "<b>Ponto de fuga 2</b><br>" + textoPonto(pf2, temPf2) + "<br><br>";
        t += "<b>Horizonte</b><br>";
        if (temPf1 && temPf2) {
            reta h = calculaReta(pf1, pf2);
            t += QString("%1x + %2y + %3 = 0").arg(h.a, 0, 'f', 1).arg(h.b, 0, 'f', 1).arg(h.c, 0, 'f', 1);
        } else {
            t += "<span style='color:gray'>precisa dos dois pontos de fuga</span>";
        }
        t += "<br><br>";
        t += "<b>Ponto de fuga vertical</b><br>" + textoPonto(v, temV) + "<br><br>";

        t += "<b>Referência</b><br>";
        if (temReferencia)
            t += QString("%1 m<br>base %2<br>topo %3")
                     .arg(alturaConhecida, 0, 'f', 3)
                     .arg(textoPonto(AlturaConhecidaBase, true))
                     .arg(textoPonto(AlturaConhecidaTopo, true));
        else
            t += "<span style='color:gray'>não definida</span>";
        t += "<br><br>";

        t += "<b>Altura da câmera</b><br>";
        if (temAlturaCamera)
            t += QString("%1 m").arg(ultimaAlturaCamera, 0, 'f', 3);
        else
            t += "<span style='color:gray'>aparece depois da primeira medição</span>";
        t += "<br><br>";

        t += "<b>Medições</b><br>";
        if (medicoes.empty())
            t += "<span style='color:gray'>nenhuma</span>";
        for (size_t i = 0; i < medicoes.size(); i++)
            t += QString("%1: <b>%2 m</b><br>").arg(i + 1).arg(medicoes[i].altura, 0, 'f', 3);

        valores->setText(t);
    }

    // ----- perguntas (antes eram cout/cin no terminal) -----
    bool perguntaTocaChao() {
        return QMessageBox::question(this, "Base", "A base toca o chão?",
                                     QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
    }

    // ----- ações dos botões -----
    void abrirImagem() {
        QString caminho = QFileDialog::getOpenFileName(this, "Abrir imagem", QString(),
            "Imagens (*.jpg *.jpeg *.png *.bmp *.tif *.tiff);;Todos os arquivos (*)");
        if (caminho.isEmpty())
            return;

        // Lê os bytes com o Qt e decodifica com o OpenCV:
        // assim funciona mesmo com acento no caminho do arquivo
        QFile arquivo(caminho);
        if (!arquivo.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, "Erro", "Não consegui abrir o arquivo.");
            return;
        }
        QByteArray bytes = arquivo.readAll();
        std::vector<uchar> dados(bytes.begin(), bytes.end());
        cv::Mat nova = cv::imdecode(dados, cv::IMREAD_COLOR);
        if (nova.empty()) {
            QMessageBox::warning(this, "Erro", "Não consegui abrir imagem.");
            return;
        }

        int lado_maior = std::max(nova.cols, nova.rows);
        if (lado_maior > lado_maximo) {
            double fator_de_correcao = (double)lado_maximo / lado_maior;
            cv::resize(nova, nova, cv::Size(), fator_de_correcao, fator_de_correcao, cv::INTER_AREA);
        }
        imagemOriginal = nova;

        // imagem nova: tudo que foi definido antes não vale mais
        temPf1 = temPf2 = temV = temReferencia = false;
        descartaMedicoes();

        redesenhaTudo();
        ajustaTamanhoJanela();
        atualizaBotoes();
        atualizaPainel();
        mostraInstrucao("Defina os pontos de fuga 1, 2 e vertical, depois a referência e então meça.");
    }

    // Serve para os três pontos de fuga: muda só onde guarda e o texto
    void definePontoDeFuga(ponto& destino, bool& tem, std::vector<ponto>& cliques,
                           const QString& nome, const QString& dica) {
        comecaOperacao();
        mostraInstrucao("<b>" + nome + "</b><br>" + dica + "<br><br>Esc cancela.");

        ponto p = pontoDeFuga();
        if (!cancelarCliques) {
            destino = p;
            tem = true;
            cliques = cliquesOperacao;
            descartaMedicoes();
        }
        terminaOperacao();
    }

    void defineReferencia() {
        bool tocaChao = perguntaTocaChao();
        comecaOperacao();

        ponto chao, base, topo;
        if (!tocaChao) {
            mostraInstrucao("<b>Referência</b><br>Clique o ponto do chão logo abaixo da referência.<br><br>Esc cancela.");
            chao = pegaPonto();
            if (cancelarCliques) { terminaOperacao(); return; }
        }
        mostraInstrucao("<b>Referência</b><br>Clique a base e depois o topo da referência.<br><br>Esc cancela.");
        base = pegaPonto();
        if (cancelarCliques) { terminaOperacao(); return; }
        topo = pegaPonto();
        if (cancelarCliques) { terminaOperacao(); return; }
        if (tocaChao)
            chao = base;

        bool ok;
        double altura = QInputDialog::getDouble(this, "Referência",
            "Altura da referência (base até topo, em metros):", 2.10, 0.001, 10000, 3, &ok);
        if (ok) {
            AlturaConhecidaChao = chao;
            AlturaConhecidaBase = base;
            AlturaConhecidaTopo = topo;
            alturaConhecida = altura;
            temReferencia = true;
            descartaMedicoes();
        }
        terminaOperacao();
    }

    void medir() {
        if (!temPf1 || !temPf2 || !temV || !temReferencia) {
            QString falta = "Falta fazer antes:";
            if (!temPf1) falta += "\n- Ponto de fuga 1";
            if (!temPf2) falta += "\n- Ponto de fuga 2";
            if (!temV) falta += "\n- Ponto de fuga vertical";
            if (!temReferencia) falta += "\n- Referência";
            QMessageBox::information(this, "Medir", falta);
            return;
        }

        bool tocaChao = perguntaTocaChao();
        comecaOperacao();

        if (!tocaChao) {
            mostraInstrucao("<b>Medir</b><br>Clique o ponto do chão logo abaixo do objeto.<br><br>Esc cancela.");
            QueroMedirChao = pegaPonto();
            if (cancelarCliques) { terminaOperacao(); return; }
        }
        mostraInstrucao("<b>Medir</b><br>Clique a base e depois o topo do que quer medir.<br><br>Esc cancela.");
        QueroMedirBase = pegaPonto();
        if (cancelarCliques) { terminaOperacao(); return; }
        QueroMedirTopo = pegaPonto();
        if (cancelarCliques) { terminaOperacao(); return; }
        if (tocaChao)
            QueroMedirChao = QueroMedirBase;

        double alturaCalculada = calculaAltura(QueroMedirChao, QueroMedirBase, QueroMedirTopo,
                                               AlturaConhecidaChao, AlturaConhecidaBase, AlturaConhecidaTopo, alturaConhecida,
                                               pf1, pf2, v);
        medicoes.push_back(Medicao{ QueroMedirChao, QueroMedirBase, QueroMedirTopo, alturaCalculada });
        temAlturaCamera = true;
        terminaOperacao();
    }

    void apagaUltimaMedicao() {
        if (medicoes.empty())
            return;
        medicoes.pop_back();
        if (medicoes.empty())
            temAlturaCamera = false;
        terminaOperacao();
    }

    void limpaTudo() {
        if (QMessageBox::question(this, "Limpar tudo",
                "Apagar pontos de fuga, referência e medições desta imagem?",
                QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;
        temPf1 = temPf2 = temV = temReferencia = false;
        descartaMedicoes();
        terminaOperacao();
    }

    // Deixa a janela do tamanho da foto + coluna, sem passar do tamanho da tela
    void ajustaTamanhoJanela() {
        QSize desejado(imagem.cols + 260 + 60, imagem.rows + 90);
        QSize maximo = screen()->availableGeometry().size() * 0.95;
        resize(desejado.boundedTo(maximo));
    }
};


int rodaInterface(int& argc, char* argv[]) {
    QApplication app(argc, argv);
    // Força o tema claro: com o Windows no modo escuro, o Qt usava letra branca
    // em partes que continuavam com fundo claro (como a barra de botões)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    Janela janela;
    janela.resize(1000, 650);
    janela.show();
    return app.exec();
}
