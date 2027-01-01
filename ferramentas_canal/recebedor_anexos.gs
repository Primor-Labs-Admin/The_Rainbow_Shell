// Recebedor dos anexos do "Enviar chamado" (The Rainbow Shell). Roda na conta do canal; veja docs/CHAMADO_COM_ANEXO.md.
// Recebe {"imagem": JPEG, "som": WAV} em base64 (um ou os dois), guarda numa pasta privada do Drive e devolve só o id.
const PASTA = 'Anexos dos chamados';
const MAX_IMAGEM = 1500000;
const MAX_SOM = 6000000;
const MAX_POR_DIA = 150;
const MAX_BYTES_POR_DIA = 400000000;

function doPost(e) {
  const trava = LockService.getScriptLock();
  try {
    const texto = e && e.postData ? e.postData.contents : '';
    if (!texto || texto.length > (MAX_IMAGEM + MAX_SOM) * 1.34 + 1000) return responder({ erro: 'tamanho' });
    const d = JSON.parse(texto);
    const partes = [];
    if (d.imagem !== undefined) partes.push(ler_(d.imagem, MAX_IMAGEM, jpeg_, 'image/jpeg', '.jpg'));
    if (d.som !== undefined) partes.push(ler_(d.som, MAX_SOM, wav_, 'audio/wav', '.wav'));
    if (!partes.length || partes.some(function (p) { return !p; })) return responder({ erro: 'formato' });
    const total = partes.reduce(function (s, p) { return s + p.bytes.length; }, 0);

    trava.waitLock(10000);
    const agora = new Date();
    const dia = Utilities.formatDate(agora, 'America/Sao_Paulo', 'yyyy-MM-dd');
    const props = PropertiesService.getScriptProperties();
    const mesmo = props.getProperty('dia') === dia;
    const quantos = (mesmo ? Number(props.getProperty('quantos')) : 0) + 1;
    const bytes = (mesmo ? Number(props.getProperty('bytes')) : 0) + total;
    if (quantos > MAX_POR_DIA || bytes > MAX_BYTES_POR_DIA) return responder({ erro: 'limite' });
    props.setProperties({ dia: dia, quantos: String(quantos), bytes: String(bytes) });

    const nome = 'chamado-' + Utilities.formatDate(agora, 'America/Sao_Paulo', 'yyyy-MM-dd-HHmmss') + '-' + quantos;
    const juntos = partes.length > 1;
    const destino = juntos ? pasta_(props).createFolder(nome) : pasta_(props);
    let id = destino.getId();
    partes.forEach(function (p) {
      const a = gravar_(destino, p, nome + p.fim);
      if (!juntos) id = a.getId();
    });
    return responder({ id: id, pasta: juntos });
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

// O Drive às vezes cria o arquivo vazio: confere o tamanho e tenta de novo. Sem sucesso, o jogo avisa e nada se perde.
function gravar_(destino, p, nome) {
  for (let i = 0; i < 3; i++) {
    const a = destino.createFile(Utilities.newBlob(p.bytes, p.tipo, nome));
    if (DriveApp.getFileById(a.getId()).getSize() === p.bytes.length) return a;
    a.setTrashed(true);
    Utilities.sleep(500);
  }
  throw new Error('gravação');
}

function ler_(b64, max, confere, tipo, fim) {
  if (typeof b64 !== 'string' || b64.length > Math.ceil(max / 3) * 4 + 4) return null;
  const bytes = Utilities.base64Decode(b64);
  return bytes.length > 100 && bytes.length <= max && confere(bytes) ? { bytes: bytes, tipo: tipo, fim: fim } : null;
}

// Os bytes do Apps Script vêm com sinal.
function jpeg_(b) {
  const n = b.length;
  return (b[0] & 255) === 0xFF && (b[1] & 255) === 0xD8 && (b[2] & 255) === 0xFF && (b[n - 2] & 255) === 0xFF && (b[n - 1] & 255) === 0xD9;
}

function wav_(b) {
  const t = function (i) { return String.fromCharCode(b[i], b[i + 1], b[i + 2], b[i + 3]); };
  return t(0) === 'RIFF' && t(8) === 'WAVE';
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
