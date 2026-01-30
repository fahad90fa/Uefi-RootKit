import { useState, useEffect } from 'react'
import { useNavigate } from 'react-router-dom'
import {
  Box, Card, CardContent, TextField, Button,
  Typography, Alert, CircularProgress
} from '@mui/material'
import { Security, VpnKey } from '@mui/icons-material'
import { useAuth } from '../context/AuthContext'

export default function LoginPage() {
  const navigate = useNavigate()
  const { login, verifyTotp, isAuthenticated, totpRequired } = useAuth()
  const [username, setUsername] = useState('')
  const [password, setPassword] = useState('')
  const [totpCode, setTotpCode] = useState('')
  const [error, setError] = useState('')
  const [loading, setLoading] = useState(false)

  useEffect(() => {
    if (isAuthenticated) {
      navigate('/dashboard')
    }
  }, [isAuthenticated, navigate])

  const handleLogin = async (e) => {
    e.preventDefault()
    setError('')
    setLoading(true)

    const result = await login(username, password)
    
    if (result.success && !result.totp_required) {
      navigate('/dashboard')
    } else if (!result.success) {
      setError(result.error)
    }
    
    setLoading(false)
  }

  const handleTotpSubmit = async (e) => {
    e.preventDefault()
    setError('')
    setLoading(true)

    const result = await verifyTotp(totpCode)
    
    if (result.success) {
      navigate('/dashboard')
    } else {
      setError(result.error)
      setTotpCode('')
    }
    
    setLoading(false)
  }

  return (
    <Box
      className="cyber-grid"
      sx={{
        minHeight: '100vh',
        display: 'flex',
        alignItems: 'center',
        justifyContent: 'center',
        background: 'linear-gradient(135deg, #0a0e27 0%, #151a2f 100%)',
      }}
    >
      <Card
        className="neon-border"
        sx={{
          minWidth: 400,
          background: 'rgba(21, 26, 47, 0.95)',
          backdropFilter: 'blur(10px)',
        }}
      >
        <CardContent sx={{ p: 4 }}>
          <Box sx={{ textAlign: 'center', mb: 4 }}>
            <Security sx={{ fontSize: 60, color: '#00ff41', mb: 2 }} className="neon-text" />
            <Typography variant="h4" className="neon-text" sx={{ fontWeight: 700, letterSpacing: 2 }}>
              TIER-0 C2
            </Typography>
            <Typography variant="body2" sx={{ color: '#666', mt: 1 }}>
              AUTHENTICATED ACCESS REQUIRED
            </Typography>
          </Box>

          {error && (
            <Alert severity="error" sx={{ mb: 3 }}>
              {error}
            </Alert>
          )}

          {!totpRequired ? (
            <form onSubmit={handleLogin}>
              <TextField
                fullWidth
                label="Username"
                variant="outlined"
                value={username}
                onChange={(e) => setUsername(e.target.value)}
                disabled={loading}
                sx={{ mb: 2 }}
                InputProps={{
                  style: { fontFamily: 'JetBrains Mono' }
                }}
              />
              <TextField
                fullWidth
                label="Password"
                type="password"
                variant="outlined"
                value={password}
                onChange={(e) => setPassword(e.target.value)}
                disabled={loading}
                sx={{ mb: 3 }}
                InputProps={{
                  style: { fontFamily: 'JetBrains Mono' }
                }}
              />
              <Button
                fullWidth
                type="submit"
                variant="contained"
                disabled={loading || !username || !password}
                sx={{
                  py: 1.5,
                  background: 'linear-gradient(90deg, #00ff41 0%, #00cc33 100%)',
                  color: '#000',
                  fontWeight: 700,
                  letterSpacing: 1,
                  '&:hover': {
                    background: 'linear-gradient(90deg, #00cc33 0%, #009926 100%)',
                  },
                  '&:disabled': {
                    background: '#333',
                    color: '#666',
                  }
                }}
              >
                {loading ? <CircularProgress size={24} /> : 'AUTHENTICATE'}
              </Button>
            </form>
          ) : (
            <form onSubmit={handleTotpSubmit}>
              <Box sx={{ textAlign: 'center', mb: 3 }}>
                <VpnKey sx={{ fontSize: 48, color: '#ffaa00', mb: 1 }} />
                <Typography variant="h6" sx={{ color: '#ffaa00', fontWeight: 600 }}>
                  TWO-FACTOR AUTHENTICATION
                </Typography>
                <Typography variant="body2" sx={{ color: '#666', mt: 1 }}>
                  Enter your 6-digit TOTP code
                </Typography>
              </Box>
              <TextField
                fullWidth
                label="TOTP Code"
                variant="outlined"
                value={totpCode}
                onChange={(e) => setTotpCode(e.target.value.replace(/\D/g, '').slice(0, 6))}
                disabled={loading}
                sx={{ mb: 3 }}
                InputProps={{
                  style: { 
                    fontFamily: 'JetBrains Mono',
                    fontSize: '1.5rem',
                    textAlign: 'center',
                    letterSpacing: '0.5rem'
                  }
                }}
                inputProps={{
                  maxLength: 6,
                  style: { textAlign: 'center' }
                }}
              />
              <Button
                fullWidth
                type="submit"
                variant="contained"
                disabled={loading || totpCode.length !== 6}
                sx={{
                  py: 1.5,
                  background: 'linear-gradient(90deg, #ffaa00 0%, #ff8800 100%)',
                  color: '#000',
                  fontWeight: 700,
                  letterSpacing: 1,
                  '&:hover': {
                    background: 'linear-gradient(90deg, #ff8800 0%, #ff6600 100%)',
                  },
                  '&:disabled': {
                    background: '#333',
                    color: '#666',
                  }
                }}
              >
                {loading ? <CircularProgress size={24} /> : 'VERIFY'}
              </Button>
            </form>
          )}

          <Typography 
            variant="caption" 
            sx={{ 
              display: 'block',
              textAlign: 'center',
              color: '#666',
              mt: 3 
            }}
          >
            Tier-0 Offensive Infrastructure v1.0
          </Typography>
        </CardContent>
      </Card>
    </Box>
  )
}
