import { createContext, useContext, useState, useEffect } from 'react'
import axios from 'axios'

const AuthContext = createContext(null)

export const useAuth = () => {
  const context = useContext(AuthContext)
  if (!context) {
    throw new Error('useAuth must be used within AuthProvider')
  }
  return context
}

export const AuthProvider = ({ children }) => {
  const [user, setUser] = useState(null)
  const [token, setToken] = useState(localStorage.getItem('c2_token'))
  const [loading, setLoading] = useState(true)
  const [totpRequired, setTotpRequired] = useState(false)
  const [tempCredentials, setTempCredentials] = useState(null)

  useEffect(() => {
    const storedToken = localStorage.getItem('c2_token')
    if (storedToken) {
      axios.defaults.headers.common['Authorization'] = `Bearer ${storedToken}`
      validateToken()
    } else {
      setLoading(false)
    }
  }, [])

  const validateToken = async () => {
    try {
      const response = await axios.get('/api/auth/validate')
      const storedToken = localStorage.getItem('c2_token')
      setToken(storedToken)
      setUser(response.data.user)
      setLoading(false)
    } catch (error) {
      setLoading(false)
      logout()
    }
  }

  const login = async (username, password) => {
    try {
      const response = await axios.post('/api/auth/login', {
        username,
        password
      })

      if (response.data.totp_required) {
        setTotpRequired(true)
        setTempCredentials({ username, password })
        return { success: true, totp_required: true }
      }

      const { access_token, user: userData } = response.data
      setToken(access_token)
      setUser(userData)
      localStorage.setItem('c2_token', access_token)
      axios.defaults.headers.common['Authorization'] = `Bearer ${access_token}`

      return { success: true, totp_required: false }
    } catch (error) {
      console.error('Login failed:', error)
      return { 
        success: false, 
        error: error.response?.data?.message || 'Login failed' 
      }
    }
  }

  const verifyTotp = async (totpCode) => {
    try {
      if (!tempCredentials) {
        throw new Error('No pending authentication')
      }

      const response = await axios.post('/api/auth/totp', {
        totp_code: totpCode
      })

      const { access_token, user: userData } = response.data
      localStorage.setItem('c2_token', access_token)
      axios.defaults.headers.common['Authorization'] = `Bearer ${access_token}`
      setUser(userData)
      setTotpRequired(false)
      setTempCredentials(null)
      setToken(access_token)

      return { success: true }
    } catch (error) {
      console.error('TOTP verification failed:', error)
      return { 
        success: false, 
        error: error.response?.data?.message || 'TOTP verification failed' 
      }
    }
  }

  const logout = () => {
    setToken(null)
    setUser(null)
    setTotpRequired(false)
    setTempCredentials(null)
    localStorage.removeItem('c2_token')
    delete axios.defaults.headers.common['Authorization']
  }

  const value = {
    user,
    token,
    loading,
    totpRequired,
    isAuthenticated: !!token && !!user,
    login,
    verifyTotp,
    logout
  }

  return <AuthContext.Provider value={value}>{children}</AuthContext.Provider>
}
