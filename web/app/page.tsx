'use client';

import { useEffect, useState } from 'react';

import { starterExamples } from '../lib/examples';

type Example = {
  name: string;
  source: string;
};

type RunResult = {
  ok: boolean;
  errorType?: string;
  message?: string;
  stdout?: string;
  stderr?: string;
  cOutput?: string;
};

function mergeExamples(primary: Example[], secondary: Example[]) {
  const merged: Example[] = [];
  const seen = new Set<string>();

  for (const item of [...primary, ...secondary]) {
    if (!item?.name || !item?.source || seen.has(item.name)) {
      continue;
    }
    seen.add(item.name);
    merged.push(item);
  }

  return merged;
}

function sanitizeRuntimeOutput(text: string | undefined) {
  if (!text) {
    return '';
  }

  return text
    .split('\n')
    .filter((line) => !line.startsWith('Wrote C output to '))
    .join('\n');
}

const starterSource = [
  'dhoro title = "TinyBanglish";',
  'dekhao title;',
  '',
  'dhoro count = 0;',
  'ghuro (dhoro i = 0; i choto 3; i = i + 1) dekhao i;'
].join('\n');

const apiBase = process.env.NEXT_PUBLIC_TINYBANGLISH_API_URL ?? 'http://127.0.0.1:8000';

function encodeSource(source: string) {
  return typeof window === 'undefined' ? '' : window.btoa(unescape(encodeURIComponent(source)));
}

function decodeSource(value: string) {
  return decodeURIComponent(escape(window.atob(value)));
}

export default function Page() {
  const [source, setSource] = useState(starterSource);
  const [output, setOutput] = useState('Press Run to compile and execute your program.');
  const [examples, setExamples] = useState<Example[]>(starterExamples);
  const [loading, setLoading] = useState(false);
  const [shareLink, setShareLink] = useState('');
  const [outputStatus, setOutputStatus] = useState<'idle' | 'running' | 'success' | 'error'>('idle');

  useEffect(() => {
    const saved = window.localStorage.getItem('tinybanglish-source');
    if (saved) {
      setSource(saved);
    }

    const url = new URL(window.location.href);
    const encoded = url.searchParams.get('source');
    if (encoded) {
      try {
        setSource(decodeSource(encoded));
      } catch {
        setOutput('Unable to load shared source from the URL.');
        setOutputStatus('error');
      }
    }

    fetch(`${apiBase}/examples`)
      .then((response) => response.json())
      .then((data) => {
        if (Array.isArray(data.examples) && data.examples.length > 0) {
          setExamples(mergeExamples(data.examples, starterExamples));
        }
      })
      .catch(() => {
        setExamples(starterExamples);
      });
  }, []);

  useEffect(() => {
    window.localStorage.setItem('tinybanglish-source', source);
  }, [source]);

  useEffect(() => {
    const url = new URL(window.location.href);
    url.searchParams.set('source', encodeSource(source));
    setShareLink(url.toString());
  }, [source]);

  async function runSource() {
    setLoading(true);
    setOutputStatus('running');
    setOutput('Running TinyBanglish...');

    try {
      const response = await fetch(`${apiBase}/api/run`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ source, run: true })
      });

      const result = (await response.json()) as RunResult;
      if (result.ok) {
        const cleanedStdout = sanitizeRuntimeOutput(result.stdout);
        const cleanedStderr = sanitizeRuntimeOutput(result.stderr);
        const output = [cleanedStdout, cleanedStderr].filter((s) => s.length > 0).join('\n\n');
        setOutput(output || 'Program finished.');
        setOutputStatus('success');
      } else {
        setOutput(`${result.errorType ?? 'error'}: ${result.message ?? 'Unknown failure.'}`);
        setOutputStatus('error');
      }
    } catch (error) {
      setOutput(`network error: ${error instanceof Error ? error.message : 'Unable to reach backend.'}`);
      setOutputStatus('error');
    } finally {
      setLoading(false);
    }
  }

  async function copyShareLink() {
    if (!shareLink) {
      setOutput('Share link is not ready yet.');
      return;
    }

    await navigator.clipboard.writeText(shareLink);
    setOutput('Share link copied to clipboard.');
  }

  return (
    <main className="shell">
      <section className="hero">
        <div>
          <p className="eyebrow">TinyBanglish Playground</p>
          <h1>TinyBanglish</h1>
          <p className="subtitle">Playful compiler UI for the language.</p>
          <p className="lede">
            Edit Banglish code, run it through the Python backend, inspect output, and share examples with a single link.
          </p>
        </div>
      </section>

      <section className="workspace">
        <aside className="examplesPanel">
          <section className="panel">
            <h2>Examples</h2>
            <div className="exampleList">
              {examples.map((example) => (
                <button key={example.name} onClick={() => setSource(example.source)}>
                  {example.name}
                </button>
              ))}
            </div>
          </section>
        </aside>

        <div className="editorPane">
          <div className="toolbar">
            <button onClick={runSource} disabled={loading}>{loading ? 'Running…' : 'Run'}</button>
            <button onClick={() => { setSource(''); setOutput('Press Run to compile and execute your program.'); setOutputStatus('idle'); }}>Clear</button>
          </div>

          <textarea
            value={source}
            onChange={(event) => setSource(event.target.value)}
            spellCheck={false}
            aria-label="TinyBanglish source editor"
          />
        </div>

        <aside className={`outputPanel ${outputStatus}`}>
          <section className="panel">
            <div className={`output-status ${outputStatus}`}>
              {outputStatus === 'running' && 'Running...'}
              {outputStatus === 'success' && '✓ Success'}
              {outputStatus === 'error' && '✗ Error'}
              {outputStatus === 'idle' && 'Ready'}
            </div>
            <h2>Output</h2>
            <pre>{output}</pre>
          </section>
        </aside>
      </section>
    </main>
  );
}