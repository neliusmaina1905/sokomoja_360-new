// pages/api/seller/create-listing.js

import Head from 'next/head'
import Link from 'next/link'
import { useState, useEffect } from 'react'
import { useRouter } from 'next/router'
import { toast } from 'react-toastify'
import locations from 'data/locations.json'

export default function CreateListingPage() {
  const router = useRouter()

  // ── 1) First-level groups
  const categoryMap = {
    Goods: [
      'Electronics & Appliances',
      'Fashion & Apparel',
      'Home & Living',
      'Agro & Food',
      'Automotive & Industrial',
      'Health & Beauty',
      'Sports & Outdoors',
      'Arts, Crafts & Hobbies',
      'Books, Music & Media',
      'Digital Goods',
    ],
    Services: [
      'Home & Repair',
      'Professional & Business',
      'Events & Catering',
      'Transportation & Logistics',
      'IT & Digital Services',
      'Education & Tutoring',
      'Health & Wellness',
      'Personal Care & Beauty',
      'Financial & Legal',
      'Recreation & Entertainment',
    ],
  }

  // ── 2) Third-level for every sub-category
  const detailMap = {
    // …same as before…
  }

  const [formData, setFormData] = useState({
    title: '',
    description: '',
    priceMin: '',
    priceMax: '',
    categoryGroup: '',
    category: '',
    subcategory: '',
    county: '',
    constituency: '',
    ward: '',
    nearbyTown: '',
    externalVideoLink: '',
  })
  const [constituencies, setConstituencies] = useState([])
  const [wards, setWards]                   = useState([])
  const [details, setDetails]               = useState([])
  const [images, setImages]                 = useState([])
  const [video, setVideo]                   = useState(null)
  const [error, setError]                   = useState('')
  const [loading, setLoading]               = useState(false)

  const MAX_IMAGE = 5 * 1024 * 1024
  const MAX_VIDEO = 25 * 1024 * 1024

  // update constituencies/wards when location changes
  useEffect(() => {
    if (formData.county) {
      setConstituencies(Object.keys(locations[formData.county] || {}))
    } else {
      setConstituencies([])
    }
    setFormData(f => ({ ...f, constituency: '', ward: '' }))
    setWards([])
  }, [formData.county])

  useEffect(() => {
    if (formData.county && formData.constituency) {
      setWards(locations[formData.county][formData.constituency] || [])
    } else {
      setWards([])
    }
    setFormData(f => ({ ...f, ward: '' }))
  }, [formData.constituency, formData.county])

  // update detail-options when sub-category changes
  useEffect(() => {
    if (detailMap[formData.category]) {
      setDetails(detailMap[formData.category])
    } else {
      setDetails([])
    }
    setFormData(f => ({ ...f, subcategory: '' }))
  }, [formData.category])

  const handleChange = e => {
    const { name, value } = e.target
    setFormData(f => ({ ...f, [name]: value }))
  }

  const handleImageUpload = e => {
    const valid = [...e.target.files].filter(f => {
      if (f.size > MAX_IMAGE) {
        toast.error(`${f.name} exceeds 5 MB`)
        return false
      }
      return true
    })
    setImages(valid)
  }

  const handleVideoUpload = e => {
    const f = e.target.files[0]
    if (f) {
      if (f.size > MAX_VIDEO) {
        toast.error(`${f.name} exceeds 25 MB`)
      } else {
        setVideo(f)
        setFormData(fd => ({ ...fd, externalVideoLink: '' }))
      }
    }
  }

  const handleSubmit = async e => {
    e.preventDefault()
    setError('')

    // basic validations
    if (!formData.categoryGroup || !formData.category) {
      setError('Choose Goods/Services and sub-category.')
      return
    }
    if (details.length && !formData.subcategory) {
      setError('Pick a detail under that sub-category.')
      return
    }
    if (!video && !formData.externalVideoLink) {
      setError('Upload a video or provide an external link.')
      return
    }

    setLoading(true)
    try {
      const fd = new FormData()

      // append exactly the fields your API expects:
      fd.append('title',       formData.title)
      fd.append('description', formData.description)
      fd.append('priceMin',    formData.priceMin)
      fd.append('priceMax',    formData.priceMax)
      fd.append('categoryGroup', formData.categoryGroup)
      fd.append('category',      formData.category)
      fd.append('subcategory',   formData.subcategory)
      fd.append('county',        formData.county)
      fd.append('constituency',  formData.constituency)
      fd.append('ward',          formData.ward)
      fd.append('nearbyTown',    formData.nearbyTown)

      // video vs external
      if (video) {
        fd.append('video', video)
      } else {
        fd.append('externalVideoLink', formData.externalVideoLink)
      }

      images.forEach(img => fd.append('images', img))

      const res = await fetch('/api/seller/listings', {
        method: 'POST',
        body: fd,
      })
      const data = await res.json()
      if (!res.ok) throw new Error(data.message || 'Failed to create')

      toast.success(data.message || 'Listing created!')
      router.push('/dashboard/seller')
    } catch (err) {
      console.error(err)
      setError(err.message)
    } finally {
      setLoading(false)
    }
  }

  return (
    <>
      <Head>
        <title>Create Listing | SokoMoja</title>
        <meta name="viewport" content="width=device-width, initial-scale=1" />
      </Head>
      <main
        className="d-flex align-items-center justify-content-center"
        style={{ minHeight: '100vh', backgroundColor: '#001f3f' }}
      >
        <div className="card shadow-lg" style={{ maxWidth: 700, width: '100%' }}>
          <div className="card-body">
            <h2 className="card-title text-center text-dark mb-4">
              + Add New Listing
            </h2>
            {error && <div className="alert alert-danger">{error}</div>}
            <form onSubmit={handleSubmit} encType="multipart/form-data" noValidate>
              {/* … all your other form fields … */}

              {/* Price */}
              <div className="mb-3">
                <label className="form-label text-dark">Min Price</label>
                <input
                  type="number"
                  name="priceMin"
                  className="form-control"
                  value={formData.priceMin}
                  onChange={handleChange}
                  required
                />
              </div>
              <div className="mb-3">
                <label className="form-label text-dark">Max Price</label>
                <input
                  type="number"
                  name="priceMax"
                  className="form-control"
                  value={formData.priceMax}
                  onChange={handleChange}
                  required
                />
              </div>

              {/* Category Group & Sub-Category */}
              <div className="mb-3">
                <label className="form-label text-dark">Goods or Services?</label>
                <select
                  name="categoryGroup"
                  className="form-select"
                  value={formData.categoryGroup}
                  onChange={handleChange}
                  required
                >
                  <option value="" disabled>— Select —</option>
                  {Object.keys(categoryMap).map(g => (
                    <option key={g} value={g}>{g}</option>
                  ))}
                </select>
              </div>

              {formData.categoryGroup && (
                <div className="mb-3">
                  <label className="form-label text-dark">
                    {formData.categoryGroup} Sub-Category
                  </label>
                  <select
                    name="category"
                    className="form-select"
                    value={formData.category}
                    onChange={handleChange}
                    required
                  >
                    <option value="" disabled>— Select —</option>
                    {categoryMap[formData.categoryGroup].map(opt => (
                      <option key={opt} value={opt}>{opt}</option>
                    ))}
                  </select>
                </div>
              )}

              {/* Detail / Third-Level */}
              {details.length > 0 && (
                <div className="mb-3">
                  <label className="form-label text-dark">
                    {formData.category} Type
                  </label>
                  <select
                    name="subcategory"
                    className="form-select"
                    value={formData.subcategory}
                    onChange={handleChange}
                    required
                  >
                    <option value="" disabled>— Select —</option>
                    {details.map(opt => (
                      <option key={opt} value={opt}>{opt}</option>
                    ))}
                  </select>
                </div>
              )}

              {/* …the rest of your fields (description, location, media) as before… */}

              <button
                type="submit"
                className="btn btn-warning text-dark w-100"
                disabled={loading}
              >
                {loading ? 'Submitting…' : 'Create Listing'}
              </button>

              <p className="text-center mt-3">
                <Link href="/dashboard/seller">
                  <a className="text-warning">&larr; Back to Dashboard</a>
                </Link>
              </p>
            </form>
          </div>
        </div>
      </main>
    </>
  )
}
