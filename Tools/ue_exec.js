// Runs a Python file (or inline code) in the open Unreal Editor via Python remote execution.
// Usage: node ue_exec.js <file.py | -c "code">
const path = require('path');
const { RemoteExecution, RemoteExecutionConfig } = require('C:/Users/maris/.unreal-mcp/node_modules/unreal-remote-execution');
const fs = require('fs');
(async () => {
  const code = process.argv[2] === '-c' ? process.argv[3] : fs.readFileSync(process.argv[2], 'utf8');
  const re = new RemoteExecution(new RemoteExecutionConfig(1, ['239.0.0.1', 6766], '0.0.0.0', ['127.0.0.1', 6777]));
  await re.start();
  const node = await re.getFirstRemoteNode(1000, 15000);
  await re.openCommandConnection(node, true, 15000);
  const r = await re.runCommand(code);
  for (const l of r.output || []) console.log(l.output);
  if (!r.success) console.log('FAILED:', r.result);
  re.stop(); process.exit(r.success ? 0 : 1);
})().catch(e => { console.error('ERR', e.message); process.exit(2); });
