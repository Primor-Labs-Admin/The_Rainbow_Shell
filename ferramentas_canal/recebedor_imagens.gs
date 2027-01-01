// Recebedor das imagens do "Enviar chamado" (The Rainbow Shell). Roda na conta do canal; veja docs/CHAMADO_COM_IMAGEM.md.
// Recebe um JPEG em base64, guarda numa pasta privada do Drive e devolve só o id do arquivo.
const PASTA = 'Imagens dos chamados';
const MAX_BYTES = 1500000;
const MAX_POR_DIA = 200;

function doPost(e) {
  const trava = LockService.getScriptLock();
  try {
    const texto = e && e.postData ? e.postData.contents : '';
    if (!texto || texto.length > Math.ceil(MAX_BYTES / 3) * 4 + 4) return responder({ erro: 'tamanho' });
    const bytes = Utilities.base64Decode(texto);
    const n = bytes.length;
    // Começo e fim de um JPEG (os bytes vêm com sinal).
    if (n < 100 || n > MAX_BYTES || (bytes[0] & 255) !== 0xFF || (bytes[1] & 255) !== 0xD8 || (bytes[2] & 255) !== 0xFF ||
        (bytes[n - 2] & 255) !== 0xFF || (bytes[n - 1] & 255) !== 0xD9) return responder({ erro: 'formato' });
    trava.waitLock(10000);
    const agora = new Date();
    const dia = Utilities.formatDate(agora, 'America/Sao_Paulo', 'yyyy-MM-dd');
    const props = PropertiesService.getScriptProperties();
    const hoje = props.getProperty('dia') === dia ? Number(props.getProperty('quantas')) : 0;
    if (hoje >= MAX_POR_DIA) return responder({ erro: 'limite' });
    props.setProperties({ dia: dia, quantas: String(hoje + 1) });
    const nome = 'chamado-' + Utilities.formatDate(agora, 'America/Sao_Paulo', 'yyyy-MM-dd-HHmmss') + '.jpg';
    const arquivo = pasta_(props).createFile(Utilities.newBlob(bytes, 'image/jpeg', nome));
    return responder({ id: arquivo.getId() });
  } catch (erro) {
    return responder({ erro: 'falha' });
  } finally {
    trava.releaseLock();
  }
}

// Execute uma vez no editor: pede a autorização e cria a pasta.
function preparar() {
  Logger.log(pasta_(PropertiesService.getScriptProperties()).getUrl());
}

function pasta_(props) {
  const id = props.getProperty('pasta');
  if (id) return DriveApp.getFolderById(id);
  const nova = DriveApp.createFolder(PASTA);
  props.setProperty('pasta', nova.getId());
  return nova;
}

function responder(o) {
  return ContentService.createTextOutput(JSON.stringify(o)).setMimeType(ContentService.MimeType.JSON);
}
