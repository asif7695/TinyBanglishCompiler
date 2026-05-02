import './globals.css';

export const metadata = {
  title: 'TinyBanglish',
  description: 'A playful playground for the TinyBanglish language.'
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="en">
      <body>{children}</body>
    </html>
  );
}